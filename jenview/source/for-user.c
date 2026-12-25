#include "../include/jenview.h"
#include "internal.h"




static jenview_app g_app = { 0 };




bool jenview_init(const char *title, int width, int height)
{
        jenview_sys_clear_error();

        if (width <= 0 || height <= 0)
        {
                jenview_sys_set_error("invalid window dimensions");
                return false;
        }

        return jenview_lifecycle_init(&g_app, title, width, height);
}


void jenview_destroy(void)
{
        jenview_lifecycle_destroy(&g_app);
}


const char *jenview_last_error(void)
{
        return jenview_sys_get_error();
}


bool jenview_bindfile(const char *file_path, const char *route, const char *mime_type)
{
        jenview_sys_clear_error();

        if (!file_path || file_path[0] == '\0' || !route || route[0] == '\0')
        {
                jenview_sys_set_error("invalid file path or route");
                return false;
        }

        return jenview_assets_bind_file(&g_app, file_path, route, mime_type);
}


bool jenview_bindmem(const void *data, size_t size, const char *route, const char *mime_type)
{
        jenview_sys_clear_error();

        if ((size > 0 && !data) || !route || route[0] == '\0')
        {
                jenview_sys_set_error("invalid memory asset arguments");
                return false;
        }

        return jenview_assets_bind_mem(&g_app, data, size, route, mime_type);
}


bool jenview_bindcallback(const char *name, jenview_callback_fn fn, void *user_data)
{
        jenview_sys_clear_error();

        if (!name || name[0] == '\0' || !fn)
        {
                jenview_sys_set_error("invalid callback name or function");
                return false;
        }

        return jenview_bridge_bind_callback(&g_app, name, fn, user_data);
}


bool jenview_bindinvoke(const char *name, jenview_invoke_fn fn, void *user_data)
{
        jenview_sys_clear_error();

        if (!name || name[0] == '\0' || !fn)
        {
                jenview_sys_set_error("invalid invoke handler name or function");
                return false;
        }

        return jenview_bridge_bind_invoke(&g_app, name, fn, user_data);
}


void jenview_resolve(const char *req_id, const char *result)
{
        if (!req_id || req_id[0] == '\0')
        {
                return;
        }

        jenview_bridge_reply(&g_app, req_id, true, result);
}


void jenview_reject(const char *req_id, const char *error)
{
        if (!req_id || req_id[0] == '\0')
        {
                return;
        }

        jenview_bridge_reply(&g_app, req_id, false, error);
}


void jenview_eval(const char *script)
{
        if (!script || script[0] == '\0')
        {
                return;
        }

        jenview_bridge_eval(&g_app, script);
}


void jenview_call(const char *fn_name, const char *arg)
{
        if (!fn_name || fn_name[0] == '\0')
        {
                return;
        }

        jenview_bridge_call(&g_app, fn_name, arg);
}


void jenview_run(void)
{
        jenview_lifecycle_run(&g_app);
}


void jenview_stop(void)
{
        jenview_lifecycle_stop(&g_app);
}


bool jenview_dispatch(jenview_dispatch_fn fn, void *user_data)
{
        jenview_sys_clear_error();

        if (!fn)
        {
                jenview_sys_set_error("dispatch function cannot be NULL");
                return false;
        }

        return jenview_lifecycle_dispatch(&g_app, fn, user_data);
}


void jenview_on_ready(jenview_ready_fn fn, void *user_data)
{
        jenview_lifecycle_on_ready(&g_app, fn, user_data);
}


void jenview_on_close(jenview_close_fn fn, void *user_data)
{
        jenview_lifecycle_on_close(&g_app, fn, user_data);
}


void jenview_navigate(const char *url)
{
        if (!url || url[0] == '\0')
        {
                return;
        }

        jenview_lifecycle_navigate(&g_app, url);
}


void jenview_set_title(const char *title)
{
        if (!title || title[0] == '\0')
        {
                return;
        }

        jenview_lifecycle_set_title(&g_app, title);
}


void jenview_set_size(int width, int height)
{
        if (width <= 0 || height <= 0)
        {
                return;
        }

        jenview_lifecycle_set_size(&g_app, width, height);
}


void jenview_set_min_size(int width, int height)
{
        jenview_lifecycle_set_min_size(&g_app, width, height);
}


void jenview_set_max_size(int width, int height)
{
        jenview_lifecycle_set_max_size(&g_app, width, height);
}


void jenview_set_resizable(bool resizable)
{
        jenview_lifecycle_set_resizable(&g_app, resizable);
}


void jenview_set_fullscreen(bool fullscreen)
{
        jenview_lifecycle_set_fullscreen(&g_app, fullscreen);
}


void jenview_set_maximized(bool maximized)
{
        jenview_lifecycle_set_maximized(&g_app, maximized);
}


void jenview_minimize(void)
{
        jenview_lifecycle_minimize(&g_app);
}


bool jenview_set_icon_file(const char *file_path)
{
        jenview_sys_clear_error();

        if (!file_path || file_path[0] == '\0')
        {
                jenview_sys_set_error("invalid icon file path");
                return false;
        }

        return jenview_lifecycle_set_icon_file(&g_app, file_path);
}


bool jenview_set_icon_mem(const void *data, size_t size)
{
        jenview_sys_clear_error();

        if (!data || size == 0)
        {
                jenview_sys_set_error("invalid icon buffer");
                return false;
        }

        return jenview_lifecycle_set_icon_mem(&g_app, data, size);
}


void jenview_set_devtools(bool enabled)
{
        jenview_lifecycle_set_devtools(&g_app, enabled);
}


void jenview_set_external_links(bool enabled)
{
        jenview_lifecycle_set_external_links(&g_app, enabled);
}


bool jenview_open_url(const char *url)
{
        jenview_sys_clear_error();

        if (!url || url[0] == '\0')
        {
                jenview_sys_set_error("invalid URL");
                return false;
        }

        return jenview_lifecycle_open_url(&g_app, url);
}


bool jenview_dialog_open_file(
        const char *title,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        jenview_sys_clear_error();

        if (!out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        out_path[0] = '\0';
        return jenview_lifecycle_dialog_open_file(&g_app, title, filter, out_path, out_size);
}


bool jenview_dialog_save_file(
        const char *title,
        const char *default_name,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        jenview_sys_clear_error();

        if (!out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        out_path[0] = '\0';
        return jenview_lifecycle_dialog_save_file(
                &g_app,
                title,
                default_name,
                filter,
                out_path,
                out_size
        );
}


bool jenview_dialog_pick_folder(
        const char *title,
        char *out_path,
        size_t out_size
)
{
        jenview_sys_clear_error();

        if (!out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        out_path[0] = '\0';
        return jenview_lifecycle_dialog_pick_folder(&g_app, title, out_path, out_size);
}
