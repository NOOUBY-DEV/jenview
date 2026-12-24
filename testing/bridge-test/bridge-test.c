#include "../../jenview/include/jenview.h"

#include <stdio.h>




static void on_echo(const char *arg, void *user_data)
{
        (void)user_data;

        printf("c received echo: [%s]\n", arg);
        jenview_call("on_echo_reply", arg);
}


static void on_increment(const char *arg, void *user_data)
{
        (void)arg;

        int *counter = (int *)user_data;
        (*counter)++;

        char buf[32];
        snprintf(buf, sizeof(buf), "%d", *counter);
        jenview_call("on_count", buf);
}


static void on_run_eval(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        jenview_eval("window.on_eval_done('jenview_eval works');");
}


static void on_quit(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        printf("js requested quit\n");
        jenview_stop();
}




int main(void)
{
        static const char *WINDOW_TITLE = "jenview bridge test";
        static const int WINDOW_WIDTH = 800;
        static const int WINDOW_HEIGHT = 600;

        int counter = 0;

        if (!jenview_init(WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        if (jenview_bindcallback(NULL, on_echo, NULL) ||
                jenview_bindcallback("", on_echo, NULL) ||
                jenview_bindcallback("bad\nname", on_echo, NULL) ||
                jenview_bindcallback("no_fn", NULL, NULL))
        {
                fprintf(stderr, "error: invalid bindcallback should return false\n");
                jenview_destroy();
                return 1;
        }

        bool ok = true;
        ok = ok && jenview_bindfile("testing/bridge-test/ui/index.html", "/", NULL);
        ok = ok && jenview_bindfile("testing/bridge-test/ui/style.css", "/style.css", NULL);
        ok = ok && jenview_bindfile("testing/bridge-test/ui/script.js", "/script.js", NULL);

        ok = ok && jenview_bindcallback("echo", on_echo, NULL);
        ok = ok && jenview_bindcallback("increment", on_increment, &counter);
        ok = ok && jenview_bindcallback("run_eval", on_run_eval, NULL);
        ok = ok && jenview_bindcallback("quit", on_quit, NULL);

        if (!ok)
        {
                fprintf(stderr, "failed to bind bridge test assets or callbacks\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        printf("bridge test exited cleanly (final count = %d)\n", counter);
        return 0;
}
