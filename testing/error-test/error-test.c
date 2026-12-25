#include "../../jenview/include/jenview.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>




static void dummy_cb(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;
}


static void dummy_dispatch(void *user_data)
{
        (void)user_data;
}


static bool expect_error(const char *label, const char *must_contain)
{
        const char *err = jenview_last_error();
        if (!err || err[0] == '\0')
        {
                fprintf(stderr, "error [%s]: expected non-empty jenview_last_error()\n", label);
                return false;
        }

        if (must_contain && strstr(err, must_contain) == NULL)
        {
                fprintf(
                        stderr,
                        "error [%s]: expected '%s' in '%s'\n",
                        label,
                        must_contain,
                        err
                );
                return false;
        }

        return true;
}


static bool expect_cleared(const char *label)
{
        const char *err = jenview_last_error();
        if (!err || err[0] != '\0')
        {
                fprintf(stderr, "error [%s]: expected empty error, got '%s'\n", label, err ? err : "(null)");
                return false;
        }

        return true;
}


static void *worker_error_check(void *arg)
{
        bool *ok = (bool *)arg;
        *ok = true;

        if (!expect_cleared("worker initial"))
        {
                *ok = false;
                return NULL;
        }

        if (jenview_dispatch(NULL, NULL) || !expect_error("worker dispatch NULL", "NULL"))
        {
                *ok = false;
                return NULL;
        }

        return NULL;
}




int main(void)
{
        static const char ICON_SVG[] =
                "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16' width='16' height='16'>"
                "<rect width='16' height='16' fill='#4c8dff'/>"
                "</svg>";

        if (!expect_cleared("initial"))
        {
                return 1;
        }

        if (jenview_init("bad", 0, 100) || !expect_error("bad size", "dimensions"))
        {
                return 1;
        }

        if (jenview_dispatch(dummy_dispatch, NULL) || !expect_error("pre-init dispatch", "not initialized"))
        {
                return 1;
        }

        if (!jenview_init("jenview error test", 640, 400) || !expect_cleared("after init"))
        {
                return 1;
        }

        if (jenview_init("double", 640, 400) || !expect_error("double init", "already initialized"))
        {
                jenview_destroy();
                return 1;
        }

        if (jenview_bindfile("testing/error-test/missing.html", "/", NULL) ||
                !expect_error("missing file", "failed to read"))
        {
                jenview_destroy();
                return 1;
        }

        if (!jenview_bindmem("<h1>ok</h1>", 11, "/", "text/html") || !expect_cleared("bindmem clears error"))
        {
                jenview_destroy();
                return 1;
        }

        if (jenview_bindcallback("bad\nname", dummy_cb, NULL) ||
                !expect_error("bad callback name", "newline"))
        {
                jenview_destroy();
                return 1;
        }

        if (!jenview_bindcallback("good_cb", dummy_cb, NULL) || !expect_cleared("bindcallback clears error"))
        {
                jenview_destroy();
                return 1;
        }

        if (jenview_set_icon_mem("not-an-image", 12) || !expect_error("bad icon", NULL))
        {
                jenview_destroy();
                return 1;
        }

        if (!jenview_set_icon_mem(ICON_SVG, sizeof(ICON_SVG) - 1) || !expect_cleared("good icon clears error"))
        {
                jenview_destroy();
                return 1;
        }

        if (jenview_open_url("file:///etc/passwd") || !expect_error("unsafe url", "http://"))
        {
                jenview_destroy();
                return 1;
        }

        /* Verify thread-local isolation: main thread keeps its error while worker sets its own */
        bool worker_ok = false;
        pthread_t tid;
        if (pthread_create(&tid, NULL, worker_error_check, &worker_ok) != 0)
        {
                fprintf(stderr, "error: failed to spawn worker thread\n");
                jenview_destroy();
                return 1;
        }
        pthread_join(tid, NULL);

        if (!worker_ok || !expect_error("main thread preserved", "http://"))
        {
                jenview_destroy();
                return 1;
        }

        jenview_destroy();

        if (jenview_dispatch(dummy_dispatch, NULL) || !expect_error("post-destroy dispatch", "not initialized"))
        {
                return 1;
        }

        printf("error test passed\n");
        return 0;
}
