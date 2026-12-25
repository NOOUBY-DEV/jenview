#define _POSIX_C_SOURCE 200809L

#include "../../jenview/include/jenview.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>




typedef struct celebration_state
{
        int counter;
        int eval_clicks;
        bool resizable;
        bool maximized;
        bool fullscreen;
        bool devtools;
        bool close_guard;
        bool worker_busy;
} celebration_state;


typedef struct worker_progress
{
        celebration_state *state;
        int percent;
        int primes;
        int limit;
        bool done;
} worker_progress;




static void json_escape(const char *src, char *dst, size_t dst_size)
{
        size_t j = 0;

        for (size_t i = 0; src[i] != '\0' && j + 2 < dst_size; i++)
        {
                if (src[i] == '"' || src[i] == '\\')
                {
                        dst[j++] = '\\';
                }
                dst[j++] = src[i];
        }

        dst[j] = '\0';
}


static void push_toggle_state(const celebration_state *state)
{
        char buf[128];
        snprintf(
                buf,
                sizeof(buf),
                "{\"devtools\":%s,\"guard\":%s}",
                state->devtools ? "true" : "false",
                state->close_guard ? "true" : "false"
        );
        jenview_call("on_toggle_state", buf);
}


static void push_boot_info(celebration_state *state)
{
        char cwd[512] = "(unknown)";
        if (!getcwd(cwd, sizeof(cwd)))
        {
                snprintf(cwd, sizeof(cwd), "(unknown)");
        }

        char cwd_esc[1024];
        json_escape(cwd, cwd_esc, sizeof(cwd_esc));

        size_t total_bytes =
                JENVIEW_ASSET_SIZE(index_html) +
                JENVIEW_ASSET_SIZE(css_theme_css) +
                JENVIEW_ASSET_SIZE(css_layout_css) +
                JENVIEW_ASSET_SIZE(js_guide_js) +
                JENVIEW_ASSET_SIZE(js_demos_js) +
                JENVIEW_ASSET_SIZE(logo_svg);

        char payload[2048];
        snprintf(
                payload,
                sizeof(payload),
                "{\"cwd\":\"%s\",\"count\":6,\"total_kb\":\"%.1f\",\"assets\":["
                "{\"route\":\"/\",\"size\":%zu},"
                "{\"route\":\"/css/theme.css\",\"size\":%zu},"
                "{\"route\":\"/css/layout.css\",\"size\":%zu},"
                "{\"route\":\"/js/guide.js\",\"size\":%zu},"
                "{\"route\":\"/js/demos.js\",\"size\":%zu},"
                "{\"route\":\"/logo.svg\",\"size\":%zu}"
                "]}",
                cwd_esc,
                (double)total_bytes / 1024.0,
                JENVIEW_ASSET_SIZE(index_html),
                JENVIEW_ASSET_SIZE(css_theme_css),
                JENVIEW_ASSET_SIZE(css_layout_css),
                JENVIEW_ASSET_SIZE(js_guide_js),
                JENVIEW_ASSET_SIZE(js_demos_js),
                JENVIEW_ASSET_SIZE(logo_svg)
        );

        jenview_call("on_boot_info", payload);
        push_toggle_state(state);
}


static void on_ready(void *user_data)
{
        push_boot_info((celebration_state *)user_data);
}


static void on_request_boot(const char *arg, void *user_data)
{
        (void)arg;
        push_boot_info((celebration_state *)user_data);
}


static bool on_close(void *user_data)
{
        celebration_state *state = (celebration_state *)user_data;
        if (state->close_guard)
        {
                jenview_call("on_close_intercepted", "");
                return false;
        }
        return true;
}


static void on_increment(const char *arg, void *user_data)
{
        (void)arg;
        celebration_state *state = (celebration_state *)user_data;
        state->counter++;

        char buf[32];
        snprintf(buf, sizeof(buf), "%d", state->counter);
        jenview_call("on_counter_reply", buf);
}


static void on_trigger_eval(const char *arg, void *user_data)
{
        (void)arg;
        celebration_state *state = (celebration_state *)user_data;
        state->eval_clicks++;

        char js[256];
        snprintf(
                js,
                sizeof(js),
                "(function(){var el=document.getElementById('eval-banner');"
                "if(el){el.textContent='Evaluated directly from C (#%d)';el.classList.add('lit');}})();",
                state->eval_clicks
        );
        jenview_eval(js);
}


static void on_hash_fnv1a(const char *req_id, const char *arg, void *user_data)
{
        (void)user_data;
        const unsigned char *p = (const unsigned char *)(arg ? arg : "");

        uint64_t hash = 14695981039346656037ULL;
        while (*p != '\0')
        {
                hash ^= (uint64_t)(*p++);
                hash *= 1099511628211ULL;
        }

        char hex[32];
        snprintf(hex, sizeof(hex), "%016llx", (unsigned long long)hash);
        jenview_resolve(req_id, hex);
}


static void on_demo_reject(const char *req_id, const char *arg, void *user_data)
{
        (void)user_data;
        jenview_reject(req_id, (arg && arg[0]) ? arg : "Rejected from C");
}


static void dispatch_worker_ui(void *user_data)
{
        worker_progress *p = (worker_progress *)user_data;

        if (p->done)
        {
                p->state->worker_busy = false;
        }

        char json[160];
        snprintf(
                json,
                sizeof(json),
                "{\"percent\":%d,\"primes\":%d,\"limit\":%d,\"done\":%s}",
                p->percent,
                p->primes,
                p->limit,
                p->done ? "true" : "false"
        );
        jenview_call("on_worker_progress", json);
        free(p);
}


static bool is_prime(int n)
{
        if (n < 2)
        {
                return false;
        }
        for (int d = 2; d * d <= n; d++)
        {
                if (n % d == 0)
                {
                        return false;
                }
        }
        return true;
}


static void *prime_worker_main(void *arg)
{
        celebration_state *state = (celebration_state *)arg;
        static const int STEPS = 25;
        static const int CHUNK = 4000;
        struct timespec pause = { .tv_sec = 0, .tv_nsec = 45 * 1000 * 1000 };

        int primes = 0;

        for (int s = 1; s <= STEPS; s++)
        {
                int start = (s - 1) * CHUNK + 1;
                int end = s * CHUNK;

                for (int n = start; n <= end; n++)
                {
                        if (is_prime(n))
                        {
                                primes++;
                        }
                }

                nanosleep(&pause, NULL);

                worker_progress *p = malloc(sizeof(worker_progress));
                if (!p)
                {
                        break;
                }

                p->state = state;
                p->percent = (s * 100) / STEPS;
                p->primes = primes;
                p->limit = end;
                p->done = (s == STEPS);

                if (!jenview_dispatch(dispatch_worker_ui, p))
                {
                        free(p);
                        return NULL;
                }
        }

        return NULL;
}


static void on_start_worker(const char *arg, void *user_data)
{
        (void)arg;
        celebration_state *state = (celebration_state *)user_data;

        if (state->worker_busy)
        {
                return;
        }

        state->worker_busy = true;

        pthread_t tid;
        if (pthread_create(&tid, NULL, prime_worker_main, state) != 0)
        {
                state->worker_busy = false;
                return;
        }

        pthread_detach(tid);
}


static void on_set_title(const char *arg, void *user_data)
{
        (void)user_data;
        if (arg && arg[0] != '\0')
        {
                jenview_set_title(arg);
                jenview_call("on_window_status", "Updated window title via jenview_set_title().");
        }
}


static void on_win_action(const char *arg, void *user_data)
{
        celebration_state *state = (celebration_state *)user_data;
        if (!arg)
        {
                return;
        }

        if (strcmp(arg, "size-compact") == 0)
        {
                jenview_set_size(960, 640);
                jenview_call("on_window_status", "Resized window to 960x640.");
        }
        else if (strcmp(arg, "size-wide") == 0)
        {
                jenview_set_size(1160, 740);
                jenview_call("on_window_status", "Resized window to 1160x740.");
        }
        else if (strcmp(arg, "bounds-on") == 0)
        {
                jenview_set_min_size(820, 560);
                jenview_set_max_size(1280, 860);
                jenview_call("on_window_status", "Bounds locked: min 820x560, max 1280x860.");
        }
        else if (strcmp(arg, "bounds-off") == 0)
        {
                jenview_set_min_size(0, 0);
                jenview_set_max_size(0, 0);
                jenview_call("on_window_status", "Min/max size bounds cleared.");
        }
        else if (strcmp(arg, "resizable") == 0)
        {
                state->resizable = !state->resizable;
                jenview_set_resizable(state->resizable);
                jenview_call(
                        "on_window_status",
                        state->resizable ? "Window resizing enabled." : "Window resizing locked."
                );
        }
        else if (strcmp(arg, "maximize") == 0)
        {
                state->maximized = !state->maximized;
                jenview_set_maximized(state->maximized);
                jenview_call(
                        "on_window_status",
                        state->maximized ? "Window maximized." : "Window restored."
                );
        }
        else if (strcmp(arg, "fullscreen") == 0)
        {
                state->fullscreen = !state->fullscreen;
                jenview_set_fullscreen(state->fullscreen);
                jenview_call(
                        "on_window_status",
                        state->fullscreen ? "Fullscreen enabled." : "Fullscreen exited."
                );
        }
        else if (strcmp(arg, "minimize") == 0)
        {
                jenview_minimize();
        }
        else if (strcmp(arg, "devtools") == 0)
        {
                state->devtools = !state->devtools;
                jenview_set_devtools(state->devtools);
                push_toggle_state(state);
                jenview_call(
                        "on_window_status",
                        state->devtools
                                ? "DevTools enabled: right-click anywhere -> Inspect Element."
                                : "DevTools disabled."
                );
        }
        else if (strcmp(arg, "guard") == 0)
        {
                state->close_guard = !state->close_guard;
                push_toggle_state(state);
                jenview_call(
                        "on_window_status",
                        state->close_guard
                                ? "Close Guard ON: try clicking the window X button!"
                                : "Close Guard OFF: window closes normally."
                );
        }
}


static void on_dlg_open(const char *req_id, const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        char path[4096];
        if (jenview_dialog_open_file("Pick Any File", "Web & C|*.c;*.h;*.html;*.css;*.js;*.md;*.png;*.svg", path, sizeof(path)))
        {
                jenview_resolve(req_id, path);
        }
        else
        {
                jenview_reject(req_id, jenview_last_error());
        }
}


static void on_dlg_save(const char *req_id, const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        char path[4096];
        if (jenview_dialog_save_file("Save Demo File", "jenview-notes.txt", "Text Files|*.txt;*.md", path, sizeof(path)))
        {
                jenview_resolve(req_id, path);
        }
        else
        {
                jenview_reject(req_id, jenview_last_error());
        }
}


static void on_dlg_folder(const char *req_id, const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        char path[4096];
        if (jenview_dialog_pick_folder("Select a Folder", path, sizeof(path)))
        {
                jenview_resolve(req_id, path);
        }
        else
        {
                jenview_reject(req_id, jenview_last_error());
        }
}


static void on_try_unsafe_url(const char *req_id, const char *arg, void *user_data)
{
        (void)user_data;

        if (jenview_open_url(arg))
        {
                jenview_resolve(req_id, "Opened");
        }
        else
        {
                jenview_reject(req_id, jenview_last_error());
        }
}


static void on_quit(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;
        jenview_stop();
}




int main(void)
{
        celebration_state state =
        {
                .resizable = true
        };

        if (!jenview_init("jenview 1.0 — Celebration", 1040, 680))
        {
                fprintf(stderr, "jenview_init failed: %s\n", jenview_last_error());
                return 1;
        }

        jenview_set_min_size(820, 540);
        jenview_set_external_links(true);
        jenview_on_ready(on_ready, &state);
        jenview_on_close(on_close, &state);

        bool ok = true;
        ok = ok && JENVIEW_SET_ICON_ASSET(logo_svg);
        ok = ok && JENVIEW_BIND_ASSET(index_html, "/", "text/html");
        ok = ok && JENVIEW_BIND_ASSET(css_theme_css, "/css/theme.css", NULL);
        ok = ok && JENVIEW_BIND_ASSET(css_layout_css, "/css/layout.css", NULL);
        ok = ok && JENVIEW_BIND_ASSET(js_guide_js, "/js/guide.js", NULL);
        ok = ok && JENVIEW_BIND_ASSET(js_demos_js, "/js/demos.js", NULL);
        ok = ok && JENVIEW_BIND_ASSET(logo_svg, "/logo.svg", NULL);

        ok = ok && jenview_bindcallback("request_boot", on_request_boot, &state);
        ok = ok && jenview_bindcallback("increment", on_increment, &state);
        ok = ok && jenview_bindcallback("trigger_eval", on_trigger_eval, &state);
        ok = ok && jenview_bindcallback("start_worker", on_start_worker, &state);
        ok = ok && jenview_bindcallback("set_title", on_set_title, &state);
        ok = ok && jenview_bindcallback("win_action", on_win_action, &state);
        ok = ok && jenview_bindcallback("quit", on_quit, NULL);

        ok = ok && jenview_bindinvoke("hash_fnv1a", on_hash_fnv1a, NULL);
        ok = ok && jenview_bindinvoke("demo_reject", on_demo_reject, NULL);
        ok = ok && jenview_bindinvoke("dlg_open", on_dlg_open, NULL);
        ok = ok && jenview_bindinvoke("dlg_save", on_dlg_save, NULL);
        ok = ok && jenview_bindinvoke("dlg_folder", on_dlg_folder, NULL);
        ok = ok && jenview_bindinvoke("try_unsafe_url", on_try_unsafe_url, NULL);

        if (!ok)
        {
                fprintf(stderr, "setup failed: %s\n", jenview_last_error());
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();
        return 0;
}
