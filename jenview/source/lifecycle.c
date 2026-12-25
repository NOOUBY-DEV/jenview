#include "internal.h"




bool jenview_lifecycle_init(jenview_app *app, const char *title, int width, int height)
{
        static const char *DEFAULT_TITLE = "jenview";
        static const char *URI_SCHEME = "app";

        if (!app || app->is_initialized)
        {
                return false;
        }

        const char *final_title = (title && title[0] != '\0') ? title : DEFAULT_TITLE;

        jenview_os_config config =
        {
                .title = final_title,
                .width = width,
                .height = height,
                .uri_scheme = URI_SCHEME,
                .asset_cb = jenview_assets_resolve,
                .message_cb = jenview_bridge_dispatch,
                .user_data = app
        };

        jenview_os_state *os = jenview_os_create(&config);
        if (!os)
        {
                return false;
        }

        app->os = os;
        app->is_initialized = true;
        app->is_running = false;
        app->has_navigated = false;

        return true;
}


void jenview_lifecycle_destroy(jenview_app *app)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        if (app->is_running)
        {
                jenview_os_stop(app->os);
                app->is_running = false;
        }

        jenview_os_destroy(app->os);
        app->os = NULL;

        jenview_bridge_destroy(app);
        jenview_assets_destroy(app);

        app->is_initialized = false;
        app->has_navigated = false;
}


void jenview_lifecycle_run(jenview_app *app)
{
        static const char *URI_ORIGIN = "app://localhost";

        if (!app || !app->is_initialized || app->is_running)
        {
                return;
        }

        if (!app->has_navigated)
        {
                const char *entry_route = jenview_assets_get_entry_route(app);
                if (entry_route)
                {
                        size_t origin_len = jenview_sys_strlen(URI_ORIGIN);
                        size_t route_len = jenview_sys_strlen(entry_route);
                        char *entry_url = jenview_sys_malloc(origin_len + route_len + 1);

                        if (entry_url)
                        {
                                jenview_sys_memcpy(entry_url, URI_ORIGIN, origin_len);
                                jenview_sys_memcpy(entry_url + origin_len, entry_route, route_len + 1);
                                jenview_os_navigate(app->os, entry_url);
                                app->has_navigated = true;
                                jenview_sys_free(entry_url);
                        }
                }
        }

        app->is_running = true;
        jenview_os_run(app->os);
        app->is_running = false;
}


void jenview_lifecycle_stop(jenview_app *app)
{
        if (!app || !app->is_initialized || !app->is_running)
        {
                return;
        }

        app->is_running = false;
        jenview_os_stop(app->os);
}


bool jenview_lifecycle_dispatch(jenview_app *app, jenview_dispatch_fn fn, void *user_data)
{
        if (!app || !app->is_initialized || !fn)
        {
                return false;
        }

        return jenview_os_dispatch(app->os, fn, user_data);
}


void jenview_lifecycle_navigate(jenview_app *app, const char *url)
{
        if (!app || !app->is_initialized || !url)
        {
                return;
        }

        app->has_navigated = true;
        jenview_os_navigate(app->os, url);
}


void jenview_lifecycle_set_title(jenview_app *app, const char *title)
{
        if (!app || !app->is_initialized || !title)
        {
                return;
        }

        jenview_os_set_title(app->os, title);
}


void jenview_lifecycle_set_size(jenview_app *app, int width, int height)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_size(app->os, width, height);
}
