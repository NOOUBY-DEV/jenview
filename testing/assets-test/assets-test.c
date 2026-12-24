#include "../../jenview/include/jenview.h"

#include <stdio.h>




int main(void)
{
        static const char *WINDOW_TITLE = "jenview assets test";
        static const int WINDOW_WIDTH = 800;
        static const int WINDOW_HEIGHT = 600;

        if (!jenview_init(WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        if (jenview_bindfile(NULL, "/", NULL) ||
                jenview_bindfile("testing/assets-test/ui/missing.html", "/missing.html", NULL) ||
                jenview_bindfile("testing/assets-test/ui/index.html", "", NULL))
        {
                fprintf(stderr, "error: invalid bindfile call should return false\n");
                jenview_destroy();
                return 1;
        }

        bool ok = true;
        ok = ok && jenview_bindfile("testing/assets-test/ui/index.html", "/", NULL);
        ok = ok && jenview_bindfile("testing/assets-test/ui/style.css", "/style.css", NULL);
        ok = ok && jenview_bindfile("testing/assets-test/ui/js/helper.js", "js/helper.js", NULL);
        ok = ok && jenview_bindfile("testing/assets-test/ui/js/main.js", "/js/main.js", NULL);
        ok = ok && jenview_bindfile("testing/assets-test/ui/data.json", "/data.json", NULL);
        ok = ok && jenview_bindfile("testing/assets-test/ui/badge.svg", "/badge.svg", NULL);

        if (!ok)
        {
                fprintf(stderr, "failed to bind test assets\n");
                jenview_destroy();
                return 1;
        }

        jenview_run();
        jenview_destroy();

        printf("assets test exited cleanly\n");
        return 0;
}
