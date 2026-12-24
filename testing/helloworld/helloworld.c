#include "../../jenview/include/jenview.h"

#include <stdio.h>




static void on_greet(const char *arg, void *user_data)
{
        (void)user_data;

        const char *name = (arg && arg[0] != '\0') ? arg : "World";
        char reply[256];

        snprintf(reply, sizeof(reply), "Hello, %s! (from C)", name);
        jenview_call("show_greeting", reply);
}


static void on_quit(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        jenview_stop();
}




int main(void)
{
        if (!jenview_init("Hello jenview", 640, 400))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        bool ok = true;
        ok = ok && jenview_bindfile("testing/helloworld/ui/index.html", "/", NULL);
        ok = ok && jenview_bindfile("testing/helloworld/ui/style.css", "/style.css", NULL);
        ok = ok && jenview_bindfile("testing/helloworld/ui/app.js", "/app.js", NULL);

        ok = ok && jenview_bindcallback("greet", on_greet, NULL);
        ok = ok && jenview_bindcallback("quit", on_quit, NULL);

        if (!ok)
        {
                fprintf(stderr, "failed to bind helloworld assets or callbacks\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        return 0;
}
