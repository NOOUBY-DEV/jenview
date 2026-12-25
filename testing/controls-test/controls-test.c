#include "../../jenview/include/jenview.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>




typedef struct controls_test_state
{
        bool interactive;
        bool resizable;
        bool maximized;
        bool fullscreen;
        bool ready_fired;
} controls_test_state;




static void on_ready(void *user_data)
{
        controls_test_state *state = (controls_test_state *)user_data;
        state->ready_fired = true;

        if (!state->interactive)
        {
                jenview_set_min_size(400, 300);
                jenview_set_max_size(1200, 900);
                jenview_set_resizable(false);
                jenview_set_resizable(true);
                jenview_set_maximized(true);
                jenview_set_maximized(false);
                jenview_set_fullscreen(true);
                jenview_set_fullscreen(false);
                jenview_set_min_size(0, 0);
                jenview_set_max_size(0, 0);
                jenview_stop();
        }
}


static void on_action(const char *arg, void *user_data)
{
        controls_test_state *state = (controls_test_state *)user_data;
        if (!arg)
        {
                return;
        }

        if (strcmp(arg, "bounds") == 0)
        {
                jenview_set_min_size(500, 360);
                jenview_set_max_size(1000, 720);
                jenview_call("set_status", "Bounds set: min 500x360, max 1000x720");
        }
        else if (strcmp(arg, "clear-bounds") == 0)
        {
                jenview_set_min_size(0, 0);
                jenview_set_max_size(0, 0);
                jenview_call("set_status", "Bounds cleared");
        }
        else if (strcmp(arg, "resizable") == 0)
        {
                state->resizable = !state->resizable;
                jenview_set_resizable(state->resizable);
                jenview_call("set_status", state->resizable ? "Resizable: ON" : "Resizable: OFF");
        }
        else if (strcmp(arg, "maximize") == 0)
        {
                state->maximized = !state->maximized;
                jenview_set_maximized(state->maximized);
                jenview_call("set_status", state->maximized ? "Maximized: ON" : "Maximized: OFF");
        }
        else if (strcmp(arg, "fullscreen") == 0)
        {
                state->fullscreen = !state->fullscreen;
                jenview_set_fullscreen(state->fullscreen);
                jenview_call("set_status", state->fullscreen ? "Fullscreen: ON" : "Fullscreen: OFF");
        }
        else if (strcmp(arg, "minimize") == 0)
        {
                jenview_minimize();
        }
        else if (strcmp(arg, "quit") == 0)
        {
                jenview_stop();
        }
}




int main(int argc, char **argv)
{
        static const char ICON_SVG[] =
                "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64' width='64' height='64'>"
                "<rect width='64' height='64' rx='14' fill='#4c8dff'/>"
                "<circle cx='32' cy='32' r='16' fill='#ffffff'/>"
                "</svg>";

        static const char BAD_ICON[] = "not an image";

        static const char HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'>"
                "<style>"
                "body{font-family:sans-serif;background:#141820;color:#e6ebf5;padding:24px;margin:0;}"
                ".row{display:flex;flex-wrap:wrap;gap:8px;margin-top:16px;}"
                "button{background:#2a3242;color:#fff;border:1px solid #3c465c;border-radius:6px;padding:8px 14px;cursor:pointer;}"
                "button:hover{background:#3a455c;}"
                "</style></head><body>"
                "<h1>jenview window controls test</h1>"
                "<p id='status'>Ready</p>"
                "<div class='row'>"
                "<button onclick=\"jenview_call('action','bounds')\">Set Min/Max Bounds</button>"
                "<button onclick=\"jenview_call('action','clear-bounds')\">Clear Bounds</button>"
                "<button onclick=\"jenview_call('action','resizable')\">Toggle Resizable</button>"
                "<button onclick=\"jenview_call('action','maximize')\">Toggle Maximize</button>"
                "<button onclick=\"jenview_call('action','fullscreen')\">Toggle Fullscreen</button>"
                "<button onclick=\"jenview_call('action','minimize')\">Minimize</button>"
                "<button onclick=\"jenview_call('action','quit')\">Quit</button>"
                "</div>"
                "<script>"
                "window.set_status = function(s) { document.getElementById('status').textContent = s; };"
                "</script></body></html>";

        controls_test_state state =
        {
                .interactive = (argc > 1 && strcmp(argv[1], "--interactive") == 0),
                .resizable = true,
                .maximized = false,
                .fullscreen = false,
                .ready_fired = false
        };

        /* Pre-init safety checks */
        if (jenview_set_icon_mem(ICON_SVG, sizeof(ICON_SVG) - 1) ||
                jenview_set_icon_file("testing/baked-test/ui/logo.svg"))
        {
                fprintf(stderr, "error: set_icon before init should return false\n");
                return 1;
        }

        jenview_set_min_size(320, 240);
        jenview_set_max_size(1280, 720);
        jenview_set_resizable(false);
        jenview_set_fullscreen(true);
        jenview_set_maximized(true);
        jenview_minimize();

        if (!jenview_init("jenview controls test", 700, 440))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        /* Invalid icon checks */
        if (jenview_set_icon_mem(NULL, 10) ||
                jenview_set_icon_mem(ICON_SVG, 0) ||
                jenview_set_icon_mem(BAD_ICON, sizeof(BAD_ICON) - 1) ||
                jenview_set_icon_file(NULL) ||
                jenview_set_icon_file("") ||
                jenview_set_icon_file("testing/controls-test/missing.png"))
        {
                fprintf(stderr, "error: invalid set_icon calls should return false\n");
                jenview_destroy();
                return 1;
        }

        /* Valid icon checks (both memory and file) */
        if (!jenview_set_icon_mem(ICON_SVG, sizeof(ICON_SVG) - 1))
        {
                fprintf(stderr, "error: jenview_set_icon_mem failed on valid SVG\n");
                jenview_destroy();
                return 1;
        }

        if (!jenview_set_icon_file("testing/baked-test/ui/logo.svg"))
        {
                fprintf(stderr, "error: jenview_set_icon_file failed on valid SVG file\n");
                jenview_destroy();
                return 1;
        }

        jenview_set_min_size(400, 300);
        jenview_set_max_size(1400, 900);
        jenview_on_ready(on_ready, &state);

        bool ok = true;
        ok = ok && jenview_bindmem(HTML, sizeof(HTML) - 1, "/", "text/html");
        ok = ok && jenview_bindcallback("action", on_action, &state);

        if (!ok)
        {
                fprintf(stderr, "failed to bind controls test assets or callbacks\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        if (!state.ready_fired)
        {
                fprintf(stderr, "error: controls test did not complete ready cycle\n");
                return 1;
        }

        printf("controls test passed\n");
        return 0;
}
