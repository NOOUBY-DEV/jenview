#define _POSIX_C_SOURCE 200809L

#include "../../jenview/include/jenview.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>




typedef struct invoke_test_state
{
        int add_offset;
        bool received;
        bool passed;
        char message[256];
} invoke_test_state;


typedef struct async_job
{
        char *req_id;
        int input;
        int result;
} async_job;




static void on_echo(const char *req_id, const char *arg, void *user_data)
{
        (void)user_data;
        jenview_resolve(req_id, arg);
}


static void on_add_offset(const char *req_id, const char *arg, void *user_data)
{
        const invoke_test_state *state = (const invoke_test_state *)user_data;
        int value = atoi(arg);

        char buf[32];
        snprintf(buf, sizeof(buf), "%d", value + state->add_offset);
        jenview_resolve(req_id, buf);
}


static void on_fail_me(const char *req_id, const char *arg, void *user_data)
{
        (void)user_data;

        char err[128];
        snprintf(err, sizeof(err), "rejected: %s", arg ? arg : "");
        jenview_reject(req_id, err);
}


static void finish_async_double(void *user_data)
{
        async_job *job = (async_job *)user_data;

        char buf[32];
        snprintf(buf, sizeof(buf), "%d", job->result);
        jenview_resolve(job->req_id, buf);

        free(job->req_id);
        free(job);
}


static void *async_double_worker(void *arg)
{
        async_job *job = (async_job *)arg;
        struct timespec delay = { .tv_sec = 0, .tv_nsec = 15 * 1000 * 1000 };
        nanosleep(&delay, NULL);

        job->result = job->input * 2;

        if (!jenview_dispatch(finish_async_double, job))
        {
                free(job->req_id);
                free(job);
        }

        return NULL;
}


static void on_async_double(const char *req_id, const char *arg, void *user_data)
{
        (void)user_data;

        async_job *job = malloc(sizeof(async_job));
        if (!job)
        {
                jenview_reject(req_id, "out of memory");
                return;
        }

        size_t id_len = strlen(req_id);
        job->req_id = malloc(id_len + 1);
        if (!job->req_id)
        {
                free(job);
                jenview_reject(req_id, "out of memory");
                return;
        }

        memcpy(job->req_id, req_id, id_len + 1);
        job->input = atoi(arg);
        job->result = 0;

        pthread_t tid;
        if (pthread_create(&tid, NULL, async_double_worker, job) != 0)
        {
                free(job->req_id);
                free(job);
                jenview_reject(req_id, "failed to create worker thread");
                return;
        }

        pthread_detach(tid);
}


static void on_report(const char *arg, void *user_data)
{
        invoke_test_state *state = (invoke_test_state *)user_data;

        state->received = true;
        state->passed = (arg && strcmp(arg, "PASS") == 0);
        snprintf(state->message, sizeof(state->message), "%s", arg ? arg : "(null)");

        jenview_stop();
}




int main(void)
{
        static const char HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'></head><body>"
                "<h1>jenview invoke test</h1>"
                "<script>"
                "(async function() {\n"
                "  try {\n"
                "    const special = 'hello \"world\"\\npath: C:\\\\dir\\\\file';\n"
                "    const echoed = await window.jenview_invoke('echo', special);\n"
                "    if (echoed !== special) {\n"
                "      window.jenview_call('report', 'FAIL: echo mismatch');\n"
                "      return;\n"
                "    }\n"
                "    const sum = await window.jenview_invoke('add_offset', '32');\n"
                "    if (sum !== '42') {\n"
                "      window.jenview_call('report', 'FAIL: add_offset got ' + sum);\n"
                "      return;\n"
                "    }\n"
                "    let rejected_ok = false;\n"
                "    try {\n"
                "      await window.jenview_invoke('fail_me', 'boom');\n"
                "    } catch (e) {\n"
                "      rejected_ok = (e instanceof Error && e.message === 'rejected: boom');\n"
                "    }\n"
                "    if (!rejected_ok) {\n"
                "      window.jenview_call('report', 'FAIL: fail_me did not reject properly');\n"
                "      return;\n"
                "    }\n"
                "    let unknown_ok = false;\n"
                "    try {\n"
                "      await window.jenview_invoke('no_such_handler', 'x');\n"
                "    } catch (e) {\n"
                "      unknown_ok = (e instanceof Error && e.message.length > 0);\n"
                "    }\n"
                "    if (!unknown_ok) {\n"
                "      window.jenview_call('report', 'FAIL: unknown handler did not reject');\n"
                "      return;\n"
                "    }\n"
                "    let bad_name_ok = false;\n"
                "    try {\n"
                "      await window.jenview_invoke('bad\\nname', 'x');\n"
                "    } catch (e) {\n"
                "      bad_name_ok = (e instanceof Error);\n"
                "    }\n"
                "    if (!bad_name_ok) {\n"
                "      window.jenview_call('report', 'FAIL: bad name did not reject');\n"
                "      return;\n"
                "    }\n"
                "    const results = await Promise.all([\n"
                "      window.jenview_invoke('async_double', '10'),\n"
                "      window.jenview_invoke('async_double', '21'),\n"
                "      window.jenview_invoke('async_double', '50')\n"
                "    ]);\n"
                "    if (results[0] !== '20' || results[1] !== '42' || results[2] !== '100') {\n"
                "      window.jenview_call('report', 'FAIL: async Promise.all got ' + results.join(','));\n"
                "      return;\n"
                "    }\n"
                "    window.jenview_call('report', 'PASS');\n"
                "  } catch (err) {\n"
                "    window.jenview_call('report', 'FAIL: ' + String(err));\n"
                "  }\n"
                "})();\n"
                "</script></body></html>";

        invoke_test_state state =
        {
                .add_offset = 10,
                .received = false,
                .passed = false
        };

        if (jenview_bindinvoke("echo", on_echo, NULL))
        {
                fprintf(stderr, "error: bindinvoke before init should return false\n");
                return 1;
        }

        if (!jenview_init("jenview invoke test", 640, 400))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        if (jenview_bindinvoke(NULL, on_echo, NULL) ||
                jenview_bindinvoke("", on_echo, NULL) ||
                jenview_bindinvoke("bad\nname", on_echo, NULL) ||
                jenview_bindinvoke("bad\rname", on_echo, NULL) ||
                jenview_bindinvoke("no_fn", NULL, NULL))
        {
                fprintf(stderr, "error: invalid bindinvoke calls should return false\n");
                jenview_destroy();
                return 1;
        }

        bool ok = true;
        ok = ok && jenview_bindmem(HTML, sizeof(HTML) - 1, "/", "text/html");
        ok = ok && jenview_bindinvoke("echo", on_echo, NULL);
        ok = ok && jenview_bindinvoke("add_offset", on_add_offset, &state);
        ok = ok && jenview_bindinvoke("fail_me", on_fail_me, NULL);
        ok = ok && jenview_bindinvoke("async_double", on_async_double, NULL);
        ok = ok && jenview_bindcallback("report", on_report, &state);

        if (!ok)
        {
                fprintf(stderr, "failed to bind invoke test assets or handlers\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        if (!state.received || !state.passed)
        {
                fprintf(
                        stderr,
                        "error: invoke test failed (received=%d, message=%s)\n",
                        state.received,
                        state.message
                );
                return 1;
        }

        printf("invoke test passed (%s)\n", state.message);
        return 0;
}
