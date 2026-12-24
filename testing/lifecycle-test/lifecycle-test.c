#include "../../jenview/include/jenview.h"

#include <stdio.h>




int main(void)
{
        static const char *INITIAL_TITLE = "jenview lifecycle initial";
        static const char *UPDATED_TITLE = "jenview lifecycle test";
        static const int INITIAL_WIDTH = 640;
        static const int INITIAL_HEIGHT = 480;
        static const int UPDATED_WIDTH = 900;
        static const int UPDATED_HEIGHT = 600;
        static const char *TEST_URL =
                "data:text/html,<!doctype html><html>"
                "<body style='font-family:sans-serif;padding:24px'>"
                "<h1>jenview lifecycle test</h1>"
                "<p>Title should be: jenview lifecycle test</p>"
                "<p>Size should be: 900x600</p>"
                "</body></html>";

        if (jenview_init(INITIAL_TITLE, 0, INITIAL_HEIGHT))
        {
                fprintf(stderr, "error: invalid size init should return false\n");
                return 1;
        }

        if (!jenview_init(INITIAL_TITLE, INITIAL_WIDTH, INITIAL_HEIGHT))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        if (jenview_init(INITIAL_TITLE, INITIAL_WIDTH, INITIAL_HEIGHT))
        {
                fprintf(stderr, "error: double init should return false\n");
                jenview_destroy();
                return 1;
        }

        jenview_stop();
        jenview_navigate(NULL);
        jenview_set_title("");
        jenview_set_size(0, -10);

        jenview_set_title(UPDATED_TITLE);
        jenview_set_size(UPDATED_WIDTH, UPDATED_HEIGHT);
        jenview_navigate(TEST_URL);

        jenview_run();
        jenview_destroy();
        jenview_destroy();

        printf("lifecycle test exited cleanly\n");
        return 0;
}
