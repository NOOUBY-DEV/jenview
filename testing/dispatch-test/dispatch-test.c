#define _POSIX_C_SOURCE 200809L

#include "../../jenview/include/jenview.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>




typedef struct dispatch_test_state
{
        pthread_t main_thread;
        int pre_run_count;
        int worker_count;
        int nested_count;
        int post_stop_count;
        int expected_worker_dispatches;
        bool wrong_thread;
} dispatch_test_state;


typedef struct worker_payload
{
        dispatch_test_state *state;
        int worker_id;
        int step;
} worker_payload;


typedef struct worker_args
{
        dispatch_test_state *state;
        int worker_id;
        int iterations;
} worker_args;




static void maybe_stop(dispatch_test_state *state)
{
        if (state->pre_run_count == 1 &&
                state->worker_count == state->expected_worker_dispatches &&
                state->nested_count == 1)
        {
                jenview_stop();
        }
}


static void on_nested_dispatch(void *user_data)
{
        dispatch_test_state *state = (dispatch_test_state *)user_data;

        if (!pthread_equal(pthread_self(), state->main_thread))
        {
                state->wrong_thread = true;
        }

        state->nested_count++;
        jenview_eval("document.body.setAttribute('data-nested', 'ok');");
        maybe_stop(state);
}


static void on_pre_run_dispatch(void *user_data)
{
        dispatch_test_state *state = (dispatch_test_state *)user_data;

        if (!pthread_equal(pthread_self(), state->main_thread))
        {
                state->wrong_thread = true;
        }

        state->pre_run_count++;

        if (!jenview_dispatch(on_nested_dispatch, state))
        {
                fprintf(stderr, "error: nested jenview_dispatch failed\n");
                jenview_stop();
                return;
        }

        maybe_stop(state);
}


static void on_worker_dispatch(void *user_data)
{
        worker_payload *payload = (worker_payload *)user_data;
        dispatch_test_state *state = payload->state;

        if (!pthread_equal(pthread_self(), state->main_thread))
        {
                state->wrong_thread = true;
        }

        state->worker_count++;

        char title[128];
        snprintf(
                title,
                sizeof(title),
                "jenview dispatch test (%d/%d - worker %d step %d)",
                state->worker_count,
                state->expected_worker_dispatches,
                payload->worker_id,
                payload->step
        );
        jenview_set_title(title);

        free(payload);
        maybe_stop(state);
}


static void on_post_stop_dispatch(void *user_data)
{
        dispatch_test_state *state = (dispatch_test_state *)user_data;
        state->post_stop_count++;
}


static void *worker_thread_main(void *arg)
{
        worker_args *w = (worker_args *)arg;
        struct timespec delay = { .tv_sec = 0, .tv_nsec = 10 * 1000 * 1000 };

        for (int i = 1; i <= w->iterations; i++)
        {
                nanosleep(&delay, NULL);

                worker_payload *payload = malloc(sizeof(worker_payload));
                if (!payload)
                {
                        fprintf(stderr, "error: out of memory in worker %d\n", w->worker_id);
                        return NULL;
                }

                payload->state = w->state;
                payload->worker_id = w->worker_id;
                payload->step = i;

                if (!jenview_dispatch(on_worker_dispatch, payload))
                {
                        free(payload);
                        fprintf(stderr, "error: worker %d dispatch failed at step %d\n", w->worker_id, i);
                        return NULL;
                }
        }

        return NULL;
}




int main(void)
{
        static const int WORKER_COUNT = 2;
        static const int ITERATIONS_PER_WORKER = 5;
        static const char *TEST_URL =
                "data:text/html,<!doctype html><html>"
                "<body style='font-family:sans-serif;padding:24px'>"
                "<h1>jenview dispatch test</h1>"
                "<p>Running automated worker-thread dispatches...</p>"
                "</body></html>";

        dispatch_test_state state =
        {
                .main_thread = pthread_self(),
                .pre_run_count = 0,
                .worker_count = 0,
                .nested_count = 0,
                .post_stop_count = 0,
                .expected_worker_dispatches = WORKER_COUNT * ITERATIONS_PER_WORKER,
                .wrong_thread = false
        };

        if (jenview_dispatch(NULL, NULL) || jenview_dispatch(on_post_stop_dispatch, &state))
        {
                fprintf(stderr, "error: dispatch before init should return false\n");
                return 1;
        }

        if (!jenview_init("jenview dispatch test", 640, 400))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        if (jenview_dispatch(NULL, &state))
        {
                fprintf(stderr, "error: dispatch with NULL fn should return false\n");
                jenview_destroy();
                return 1;
        }

        jenview_navigate(TEST_URL);

        if (!jenview_dispatch(on_pre_run_dispatch, &state))
        {
                fprintf(stderr, "error: pre-run dispatch failed\n");
                jenview_destroy();
                return 1;
        }

        pthread_t workers[2];
        worker_args args[2];

        for (int i = 0; i < WORKER_COUNT; i++)
        {
                args[i].state = &state;
                args[i].worker_id = i + 1;
                args[i].iterations = ITERATIONS_PER_WORKER;

                if (pthread_create(&workers[i], NULL, worker_thread_main, &args[i]) != 0)
                {
                        fprintf(stderr, "error: failed to spawn worker thread %d\n", i + 1);
                        jenview_destroy();
                        return 1;
                }
        }

        jenview_run();

        for (int i = 0; i < WORKER_COUNT; i++)
        {
                pthread_join(workers[i], NULL);
        }

        if (!jenview_dispatch(on_post_stop_dispatch, &state))
        {
                fprintf(stderr, "error: expected post-stop dispatch before destroy to queue\n");
                jenview_destroy();
                return 1;
        }

        jenview_destroy();

        if (jenview_dispatch(on_post_stop_dispatch, &state))
        {
                fprintf(stderr, "error: dispatch after destroy should return false\n");
                return 1;
        }

        if (state.wrong_thread ||
                state.pre_run_count != 1 ||
                state.nested_count != 1 ||
                state.worker_count != state.expected_worker_dispatches ||
                state.post_stop_count != 0)
        {
                fprintf(
                        stderr,
                        "error: dispatch assertions failed "
                        "(wrong_thread=%d, pre_run=%d, nested=%d, worker=%d/%d, post_stop=%d)\n",
                        state.wrong_thread,
                        state.pre_run_count,
                        state.nested_count,
                        state.worker_count,
                        state.expected_worker_dispatches,
                        state.post_stop_count
                );
                return 1;
        }

        printf(
                "dispatch test passed (pre_run=%d, nested=%d, worker=%d/%d, post_stop=%d)\n",
                state.pre_run_count,
                state.nested_count,
                state.worker_count,
                state.expected_worker_dispatches,
                state.post_stop_count
        );

        return 0;
}
