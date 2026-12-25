#include "internal.h"




static bool has_prefix_ignore_case(const char *str, const char *prefix)
{
        while (*prefix != '\0')
        {
                if (*str == '\0' || jenview_sys_tolower(*str) != jenview_sys_tolower(*prefix))
                {
                        return false;
                }

                str++;
                prefix++;
        }

        return true;
}


static bool is_safe_external_url(const char *url)
{
        if (!url || url[0] == '\0')
        {
                return false;
        }

        for (const char *p = url; *p != '\0'; p++)
        {
                unsigned char ch = (unsigned char)*p;
                if (ch < 0x20 || ch == 0x7f)
                {
                        return false;
                }
        }

        return has_prefix_ignore_case(url, "http://") ||
                has_prefix_ignore_case(url, "https://") ||
                has_prefix_ignore_case(url, "mailto:");
}


static void on_os_ready(void *user_data)
{
        jenview_app *app = (jenview_app *)user_data;
        if (!app || !app->is_initialized || !app->on_ready_fn)
        {
                return;
        }

        jenview_ready_fn fn = app->on_ready_fn;
        void *cb_user_data = app->on_ready_user_data;
        fn(cb_user_data);
}


static bool on_os_close(void *user_data)
{
        jenview_app *app = (jenview_app *)user_data;
        if (!app || !app->is_initialized || !app->on_close_fn)
        {
                return true;
        }

        jenview_close_fn fn = app->on_close_fn;
        void *cb_user_data = app->on_close_user_data;
        return fn(cb_user_data);
}




bool jenview_lifecycle_init(jenview_app *app, const char *title, int width, int height)
{
        static const char *DEFAULT_TITLE = "jenview";
        static const char *URI_SCHEME = "app";

        if (!app || app->is_initialized)
        {
                jenview_sys_set_error("jenview is already initialized");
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
                .ready_cb = on_os_ready,
                .close_cb = on_os_close,
                .user_data = app
        };

        jenview_os_state *os = jenview_os_create(&config);
        if (!os)
        {
                return false;
        }

        app->os = os;
        app->on_ready_fn = NULL;
        app->on_ready_user_data = NULL;
        app->on_close_fn = NULL;
        app->on_close_user_data = NULL;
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

        app->on_ready_fn = NULL;
        app->on_ready_user_data = NULL;
        app->on_close_fn = NULL;
        app->on_close_user_data = NULL;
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
        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!fn)
        {
                jenview_sys_set_error("dispatch function cannot be NULL");
                return false;
        }

        return jenview_os_dispatch(app->os, fn, user_data);
}


void jenview_lifecycle_on_ready(jenview_app *app, jenview_ready_fn fn, void *user_data)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        app->on_ready_fn = fn;
        app->on_ready_user_data = fn ? user_data : NULL;
}


void jenview_lifecycle_on_close(jenview_app *app, jenview_close_fn fn, void *user_data)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        app->on_close_fn = fn;
        app->on_close_user_data = fn ? user_data : NULL;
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


void jenview_lifecycle_set_min_size(jenview_app *app, int width, int height)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_min_size(app->os, width, height);
}


void jenview_lifecycle_set_max_size(jenview_app *app, int width, int height)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_max_size(app->os, width, height);
}


void jenview_lifecycle_set_resizable(jenview_app *app, bool resizable)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_resizable(app->os, resizable);
}


void jenview_lifecycle_set_fullscreen(jenview_app *app, bool fullscreen)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_fullscreen(app->os, fullscreen);
}


void jenview_lifecycle_set_maximized(jenview_app *app, bool maximized)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_maximized(app->os, maximized);
}


void jenview_lifecycle_minimize(jenview_app *app)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_minimize(app->os);
}


bool jenview_lifecycle_set_icon_file(jenview_app *app, const char *file_path)
{
        static const size_t MAX_ICON_SIZE = 16 * 1024 * 1024;

        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!file_path || file_path[0] == '\0')
        {
                jenview_sys_set_error("invalid icon file path");
                return false;
        }

        unsigned char *data = NULL;
        size_t size = 0;

        if (!jenview_sys_read_file(file_path, MAX_ICON_SIZE, &data, &size))
        {
                jenview_sys_set_error("failed to read icon file");
                return false;
        }

        bool ok = jenview_os_set_icon_mem(app->os, data, size);
        jenview_sys_free(data);

        return ok;
}


bool jenview_lifecycle_set_icon_mem(jenview_app *app, const void *data, size_t size)
{
        static const size_t MAX_ICON_SIZE = 16 * 1024 * 1024;

        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!data || size == 0)
        {
                jenview_sys_set_error("invalid icon buffer");
                return false;
        }

        if (size > MAX_ICON_SIZE)
        {
                jenview_sys_set_error("icon exceeds 16 MiB limit");
                return false;
        }

        return jenview_os_set_icon_mem(app->os, data, size);
}


void jenview_lifecycle_set_devtools(jenview_app *app, bool enabled)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_devtools(app->os, enabled);
}


void jenview_lifecycle_set_external_links(jenview_app *app, bool enabled)
{
        if (!app || !app->is_initialized)
        {
                return;
        }

        jenview_os_set_external_links(app->os, enabled);
}


bool jenview_lifecycle_open_url(jenview_app *app, const char *url)
{
        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!is_safe_external_url(url))
        {
                jenview_sys_set_error("URL must use http://, https://, or mailto: with no control characters");
                return false;
        }

        return jenview_os_open_url(app->os, url);
}


bool jenview_lifecycle_dialog_open_file(
        jenview_app *app,
        const char *title,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        return jenview_os_dialog_open_file(app->os, title, filter, out_path, out_size);
}


bool jenview_lifecycle_dialog_save_file(
        jenview_app *app,
        const char *title,
        const char *default_name,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        return jenview_os_dialog_save_file(
                app->os,
                title,
                default_name,
                filter,
                out_path,
                out_size
        );
}


bool jenview_lifecycle_dialog_pick_folder(
        jenview_app *app,
        const char *title,
        char *out_path,
        size_t out_size
)
{
        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        return jenview_os_dialog_pick_folder(app->os, title, out_path, out_size);
}
