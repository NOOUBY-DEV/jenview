#define _POSIX_C_SOURCE 200809L

#include "../../jenview/include/jenview.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>




typedef struct baked_app_state
{
        int counter;
        bool self_test;
        bool test_received;
        bool test_passed;
        char test_message[256];
} baked_app_state;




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


static void on_get_info(const char *arg, void *user_data)
{
        (void)arg;
        baked_app_state *state = (baked_app_state *)user_data;

        char cwd[512] = "(unknown)";
        if (!getcwd(cwd, sizeof(cwd)))
        {
                snprintf(cwd, sizeof(cwd), "(unknown)");
        }

        const char *html_str = JENVIEW_ASSET_STR(index_html);
        size_t html_size = JENVIEW_ASSET_SIZE(index_html);

        char prefix[16];
        size_t prefix_len = html_size < 15 ? html_size : 15;
        memcpy(prefix, html_str, prefix_len);
        prefix[prefix_len] = '\0';

        char cwd_esc[1024];
        char prefix_esc[64];
        json_escape(cwd, cwd_esc, sizeof(cwd_esc));
        json_escape(prefix, prefix_esc, sizeof(prefix_esc));

        char payload[1280];
        snprintf(
                payload,
                sizeof(payload),
                "{\"cwd\":\"%s\",\"index_size\":%zu,\"prefix\":\"%s\",\"self_test\":%s}",
                cwd_esc,
                html_size,
                prefix_esc,
                state->self_test ? "true" : "false"
        );

        jenview_call("on_runtime_info", payload);
}


static void on_increment(const char *arg, void *user_data)
{
        (void)arg;
        baked_app_state *state = (baked_app_state *)user_data;

        state->counter++;

        char buf[32];
        snprintf(buf, sizeof(buf), "%d", state->counter);
        jenview_call("on_count_update", buf);
}


static void on_self_test_result(const char *arg, void *user_data)
{
        baked_app_state *state = (baked_app_state *)user_data;

        state->test_received = true;
        state->test_passed = (arg && strcmp(arg, "PASS") == 0);
        snprintf(state->test_message, sizeof(state->test_message), "%s", arg ? arg : "(null)");
        jenview_stop();
}


static void on_quit(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        jenview_stop();
}




int main(int argc, char **argv)
{
        baked_app_state state = { 0 };

        if (argc > 1 && strcmp(argv[1], "--self-test") == 0)
        {
                state.self_test = true;
        }

        if (!jenview_init("jenview baked standalone test", 760, 520))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        bool ok = true;
        ok = ok && JENVIEW_SET_ICON_ASSET(logo_svg);
        ok = ok && JENVIEW_BIND_ASSET(index_html, "/", "text/html");
        ok = ok && JENVIEW_BIND_ASSET(about_html, "/about.html", "text/html");
        ok = ok && JENVIEW_BIND_ASSET(css_base_css, "/css/base.css", NULL);
        ok = ok && JENVIEW_BIND_ASSET(css_components_css, "/css/components.css", NULL);
        ok = ok && JENVIEW_BIND_ASSET(js_ui_js, "/js/ui.js", NULL);
        ok = ok && JENVIEW_BIND_ASSET(js_app_js, "/js/app.js", NULL);
        ok = ok && JENVIEW_BIND_ASSET(logo_svg, "/logo.svg", NULL);

        ok = ok && jenview_bindcallback("get_info", on_get_info, &state);
        ok = ok && jenview_bindcallback("increment", on_increment, &state);
        ok = ok && jenview_bindcallback("self_test_result", on_self_test_result, &state);
        ok = ok && jenview_bindcallback("quit", on_quit, NULL);

        if (!ok)
        {
                fprintf(stderr, "failed to bind baked assets or callbacks\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        if (state.self_test)
        {
                if (!state.test_received || !state.test_passed)
                {
                        fprintf(
                                stderr,
                                "error: baked self-test failed (received=%d, message=%s)\n",
                                state.test_received,
                                state.test_message
                        );
                        return 1;
                }

                printf("baked standalone self-test passed (%s)\n", state.test_message);
        }

        return 0;
}
