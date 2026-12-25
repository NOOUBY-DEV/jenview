#include "../../jenview/include/jenview.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>




typedef struct bindmem_test_state
{
        bool received;
        bool passed;
        char message[256];
} bindmem_test_state;




static void on_report(const char *arg, void *user_data)
{
        bindmem_test_state *state = (bindmem_test_state *)user_data;

        state->received = true;
        state->passed = (arg && strcmp(arg, "PASS") == 0);
        snprintf(state->message, sizeof(state->message), "%s", arg ? arg : "(null)");

        jenview_stop();
}




int main(void)
{
        static const char HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'>"
                "<link rel='stylesheet' href='/style.css'>"
                "</head><body>"
                "<h1 id='title'>bindmem test</h1>"
                "<script src='/app.js'></script>"
                "</body></html>";

        static const char CSS[] =
                "body { background-color: rgb(18, 52, 86); color: white; }";

        static const char JS[] =
                "(async function() {\n"
                "  try {\n"
                "    const bg = getComputedStyle(document.body).backgroundColor;\n"
                "    if (bg !== 'rgb(18, 52, 86)') {\n"
                "      window.jenview_call('report', 'FAIL: unexpected bg ' + bg);\n"
                "      return;\n"
                "    }\n"
                "    const r1 = await fetch('/hello%20world.json?v=1');\n"
                "    if (!r1.ok) {\n"
                "      window.jenview_call('report', 'FAIL: spaced route status ' + r1.status);\n"
                "      return;\n"
                "    }\n"
                "    const j1 = await r1.json();\n"
                "    if (j1.ok !== true || j1.name !== 'jenview') {\n"
                "      window.jenview_call('report', 'FAIL: bad json payload');\n"
                "      return;\n"
                "    }\n"
                "    const r2 = await fetch('/replaced.txt');\n"
                "    const t2 = await r2.text();\n"
                "    if (t2 !== 'second-value') {\n"
                "      window.jenview_call('report', 'FAIL: replaced route got ' + t2);\n"
                "      return;\n"
                "    }\n"
                "    const r3 = await fetch('/empty.txt');\n"
                "    const t3 = await r3.text();\n"
                "    if (!r3.ok || t3.length !== 0) {\n"
                "      window.jenview_call('report', 'FAIL: empty asset check failed');\n"
                "      return;\n"
                "    }\n"
                "    const r4 = await fetch('/copied.txt');\n"
                "    const t4 = await r4.text();\n"
                "    if (t4 !== 'copied-ok') {\n"
                "      window.jenview_call('report', 'FAIL: copied buffer got ' + t4);\n"
                "      return;\n"
                "    }\n"
                "    window.jenview_call('report', 'PASS');\n"
                "  } catch (err) {\n"
                "    window.jenview_call('report', 'FAIL: ' + String(err));\n"
                "  }\n"
                "})();\n";

        static const char JSON[] = "{\"ok\":true,\"name\":\"jenview\"}";
        static const char FIRST_VAL[] = "first-value";
        static const char SECOND_VAL[] = "second-value";

        if (jenview_bindmem(HTML, sizeof(HTML) - 1, "/", "text/html"))
        {
                fprintf(stderr, "error: bindmem before init should return false\n");
                return 1;
        }

        if (!jenview_init("jenview bindmem test", 640, 400))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        if (jenview_bindmem(NULL, 10, "/bad.txt", NULL) ||
                jenview_bindmem(HTML, sizeof(HTML) - 1, "", "text/html") ||
                jenview_bindmem(HTML, sizeof(HTML) - 1, NULL, "text/html") ||
                jenview_bindmem(HTML, (size_t)65 * 1024 * 1024, "/huge.bin", NULL))
        {
                fprintf(stderr, "error: invalid bindmem calls should return false\n");
                jenview_destroy();
                return 1;
        }

        char *temp = malloc(16);
        if (!temp)
        {
                jenview_destroy();
                return 1;
        }
        memcpy(temp, "copied-ok", 9);

        bool ok = true;
        ok = ok && jenview_bindmem(HTML, sizeof(HTML) - 1, "/", "text/html");
        ok = ok && jenview_bindmem(CSS, sizeof(CSS) - 1, "style.css", NULL);
        ok = ok && jenview_bindmem(JS, sizeof(JS) - 1, "/app.js", NULL);
        ok = ok && jenview_bindmem(JSON, sizeof(JSON) - 1, "/hello world.json", NULL);
        ok = ok && jenview_bindmem(FIRST_VAL, sizeof(FIRST_VAL) - 1, "/replaced.txt", NULL);
        ok = ok && jenview_bindmem(SECOND_VAL, sizeof(SECOND_VAL) - 1, "/replaced.txt", NULL);
        ok = ok && jenview_bindmem(NULL, 0, "/empty.txt", NULL);
        ok = ok && jenview_bindmem(temp, 9, "/copied.txt", NULL);

        memset(temp, 'X', 9);
        free(temp);

        bindmem_test_state state = { 0 };
        ok = ok && jenview_bindcallback("report", on_report, &state);

        if (!ok)
        {
                fprintf(stderr, "error: failed to bind in-memory test assets\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        if (!state.received || !state.passed)
        {
                fprintf(
                        stderr,
                        "error: bindmem test failed (received=%d, message=%s)\n",
                        state.received,
                        state.message
                );
                return 1;
        }

        printf("bindmem test passed (%s)\n", state.message);
        return 0;
}
