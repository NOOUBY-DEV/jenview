#include "../../jenview/include/jenview.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>




typedef struct hooks_test_state
{
        bool interactive;
        int ready_count;
        int close_attempts;
        bool ack_received;
        bool ack_passed;
        char ack_message[128];
} hooks_test_state;




static void on_ready(void *user_data)
{
        hooks_test_state *state = (hooks_test_state *)user_data;
        state->ready_count++;

        jenview_call("on_ready_payload", "pushed-from-on-ready");
}


static bool on_close(void *user_data)
{
        hooks_test_state *state = (hooks_test_state *)user_data;
        state->close_attempts++;

        if (state->close_attempts == 1)
        {
                jenview_call("on_close_blocked", "Close blocked once! Click X again to close.");
                return false;
        }

        return true;
}


static void on_ack(const char *arg, void *user_data)
{
        hooks_test_state *state = (hooks_test_state *)user_data;

        state->ack_received = true;
        state->ack_passed = (arg && strcmp(arg, "pushed-from-on-ready") == 0);
        snprintf(state->ack_message, sizeof(state->ack_message), "%s", arg ? arg : "(null)");

        if (!state->interactive)
        {
                jenview_set_devtools(false);
                jenview_stop();
        }
}




int main(int argc, char **argv)
{
        static const char HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'>"
                "<style>"
                "body{font-family:sans-serif;background:#141820;color:#e6ebf5;padding:28px;margin:0;}"
                "code{background:rgba(255,255,255,0.08);padding:2px 6px;border-radius:4px;}"
                "</style></head><body>"
                "<h1>jenview hooks &amp; devtools test</h1>"
                "<p id='status'>Waiting for on_ready...</p>"
                "<p id='close-msg'>Right-click to test DevTools (Inspect Element). Click X to test on_close.</p>"
                "<script>"
                "window.on_ready_payload = function(msg) {"
                "  document.getElementById('status').textContent = 'Received from on_ready: ' + msg;"
                "  window.jenview_call('ack', msg);"
                "};"
                "window.on_close_blocked = function(msg) {"
                "  document.getElementById('close-msg').textContent = msg;"
                "};"
                "</script></body></html>";

        hooks_test_state state = { 0 };
        if (argc > 1 && strcmp(argv[1], "--interactive") == 0)
        {
                state.interactive = true;
        }

        /* Safe no-op calls before init */
        jenview_set_devtools(true);
        jenview_on_ready(on_ready, &state);
        jenview_on_close(on_close, &state);

        if (!jenview_init("jenview hooks test", 680, 380))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        jenview_set_devtools(true);
        jenview_on_ready(on_ready, &state);
        jenview_on_close(on_close, &state);

        bool ok = true;
        ok = ok && jenview_bindmem(HTML, sizeof(HTML) - 1, "/", "text/html");
        ok = ok && jenview_bindcallback("ack", on_ack, &state);

        if (!ok)
        {
                fprintf(stderr, "failed to bind hooks test assets or callbacks\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        if (state.ready_count < 1 || !state.ack_received || !state.ack_passed)
        {
                fprintf(
                        stderr,
                        "error: hooks test failed (ready=%d, ack_received=%d, msg=%s)\n",
                        state.ready_count,
                        state.ack_received,
                        state.ack_message
                );
                return 1;
        }

        printf(
                "hooks test passed (ready=%d, close_attempts=%d, ack=%s)\n",
                state.ready_count,
                state.close_attempts,
                state.ack_message
        );

        return 0;
}
