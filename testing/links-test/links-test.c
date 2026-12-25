#include "../../jenview/include/jenview.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>




typedef struct links_test_state
{
        bool interactive;
        bool external_enabled;
        bool page2_reached;
} links_test_state;




static void on_page2_loaded(const char *arg, void *user_data)
{
        (void)arg;
        links_test_state *state = (links_test_state *)user_data;
        state->page2_reached = true;

        if (!state->interactive)
        {
                jenview_stop();
        }
}


static void on_open_from_c(const char *arg, void *user_data)
{
        (void)user_data;

        const char *url = (arg && arg[0] != '\0') ? arg : "https://example.com";
        bool ok = jenview_open_url(url);
        jenview_call("set_status", ok ? "Opened external URL via C" : "Failed to open URL");
}


static void on_toggle_external(const char *arg, void *user_data)
{
        (void)arg;
        links_test_state *state = (links_test_state *)user_data;

        state->external_enabled = !state->external_enabled;
        jenview_set_external_links(state->external_enabled);
        jenview_call(
                "set_status",
                state->external_enabled
                        ? "External links: OPEN IN SYSTEM BROWSER"
                        : "External links: NAVIGATE INSIDE WEBVIEW"
        );
}


static void on_quit(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        jenview_stop();
}




int main(int argc, char **argv)
{
        static const char HOME_AUTO_HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'></head><body>"
                "<a id='internal' href='/page2.html'>Go to page 2</a>"
                "<script>"
                "window.addEventListener('DOMContentLoaded', function() {"
                "  document.getElementById('internal').click();"
                "});"
                "</script></body></html>";

        static const char HOME_INTERACTIVE_HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'>"
                "<style>"
                "body{font-family:sans-serif;background:#141820;color:#e6ebf5;padding:24px;margin:0;}"
                "a{color:#6aa6ff;display:block;margin:10px 0;}"
                ".row{display:flex;gap:10px;margin-top:18px;}"
                "button{background:#2a3242;color:#fff;border:1px solid #3c465c;border-radius:6px;padding:8px 14px;cursor:pointer;}"
                "</style></head><body>"
                "<h1>jenview external links test</h1>"
                "<p id='status'>External links: OPEN IN SYSTEM BROWSER</p>"
                "<a href='https://example.com'>External link: https://example.com</a>"
                "<a href='https://example.com' target='_blank'>External link (target=_blank): https://example.com</a>"
                "<a href='/page2.html'>Internal link: /page2.html (stays inside app)</a>"
                "<div class='row'>"
                "<button onclick=\"jenview_call('open_from_c','https://example.com')\">Open via jenview_open_url()</button>"
                "<button onclick=\"jenview_call('toggle_external')\">Toggle External Interception</button>"
                "<button onclick=\"jenview_call('quit')\">Quit</button>"
                "</div>"
                "<script>"
                "window.set_status = function(s) { document.getElementById('status').textContent = s; };"
                "</script></body></html>";

        static const char PAGE2_HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'>"
                "<style>"
                "body{font-family:sans-serif;background:#141820;color:#e6ebf5;padding:24px;margin:0;}"
                "a{color:#6aa6ff;}"
                "</style></head><body>"
                "<h1>Internal Page 2</h1>"
                "<p>Internal navigation still works with external link interception enabled.</p>"
                "<a href='/'>Back to Home</a>"
                "<script>window.jenview_call('page2_loaded');</script>"
                "</body></html>";

        links_test_state state =
        {
                .interactive = (argc > 1 && strcmp(argv[1], "--interactive") == 0),
                .external_enabled = true,
                .page2_reached = false
        };

        /* Pre-init validation */
        jenview_set_external_links(true);
        if (jenview_open_url("https://example.com"))
        {
                fprintf(stderr, "error: jenview_open_url before init should return false\n");
                return 1;
        }

        if (!jenview_init("jenview links test", 680, 380))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        /* Security: reject non-http(s)/mailto and control-char URLs */
        if (jenview_open_url(NULL) ||
                jenview_open_url("") ||
                jenview_open_url("javascript:alert(1)") ||
                jenview_open_url("file:///etc/passwd") ||
                jenview_open_url("ftp://example.com") ||
                jenview_open_url("https://example.com/\nbad"))
        {
                fprintf(stderr, "error: unsafe URL should be rejected by jenview_open_url\n");
                jenview_destroy();
                return 1;
        }

        jenview_set_external_links(true);

        const char *home_html = state.interactive ? HOME_INTERACTIVE_HTML : HOME_AUTO_HTML;

        bool ok = true;
        ok = ok && jenview_bindmem(home_html, strlen(home_html), "/", "text/html");
        ok = ok && jenview_bindmem(PAGE2_HTML, sizeof(PAGE2_HTML) - 1, "/page2.html", "text/html");
        ok = ok && jenview_bindcallback("page2_loaded", on_page2_loaded, &state);
        ok = ok && jenview_bindcallback("open_from_c", on_open_from_c, &state);
        ok = ok && jenview_bindcallback("toggle_external", on_toggle_external, &state);
        ok = ok && jenview_bindcallback("quit", on_quit, NULL);

        if (!ok)
        {
                fprintf(stderr, "failed to bind links test assets or callbacks\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        if (!state.interactive && !state.page2_reached)
        {
                fprintf(stderr, "error: internal navigation did not reach /page2.html\n");
                return 1;
        }

        printf("links test passed\n");
        return 0;
}
