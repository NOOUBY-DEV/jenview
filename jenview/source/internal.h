#ifndef JENVIEW_INTERNAL_H
#define JENVIEW_INTERNAL_H

#include "../include/jenview.h" // IWYU pragma: export
#include "syswrap.h" // IWYU pragma: export
#include "os-bindings/os-bindings.h" // IWYU pragma: export




typedef struct jenview_asset
{
        char *route;
        char *mime_type;
        unsigned char *data;
        size_t size;
} jenview_asset;


typedef struct jenview_callback
{
        char *name;
        jenview_callback_fn fn;
        void *user_data;
} jenview_callback;


typedef struct jenview_invoke
{
        char *name;
        jenview_invoke_fn fn;
        void *user_data;
} jenview_invoke;


typedef struct jenview_app
{
        jenview_os_state *os;
        jenview_asset *assets;
        size_t asset_count;
        size_t asset_capacity;
        jenview_callback *callbacks;
        size_t callback_count;
        size_t callback_capacity;
        jenview_invoke *invokes;
        size_t invoke_count;
        size_t invoke_capacity;
        jenview_ready_fn on_ready_fn;
        void *on_ready_user_data;
        jenview_close_fn on_close_fn;
        void *on_close_user_data;
        bool is_initialized;
        bool is_running;
        bool has_navigated;
} jenview_app;




bool jenview_lifecycle_init(jenview_app *app, const char *title, int width, int height);
void jenview_lifecycle_destroy(jenview_app *app);

void jenview_lifecycle_run(jenview_app *app);
void jenview_lifecycle_stop(jenview_app *app);
bool jenview_lifecycle_dispatch(jenview_app *app, jenview_dispatch_fn fn, void *user_data);

void jenview_lifecycle_on_ready(jenview_app *app, jenview_ready_fn fn, void *user_data);
void jenview_lifecycle_on_close(jenview_app *app, jenview_close_fn fn, void *user_data);

void jenview_lifecycle_navigate(jenview_app *app, const char *url);
void jenview_lifecycle_set_title(jenview_app *app, const char *title);
void jenview_lifecycle_set_size(jenview_app *app, int width, int height);
void jenview_lifecycle_set_min_size(jenview_app *app, int width, int height);
void jenview_lifecycle_set_max_size(jenview_app *app, int width, int height);
void jenview_lifecycle_set_resizable(jenview_app *app, bool resizable);
void jenview_lifecycle_set_fullscreen(jenview_app *app, bool fullscreen);
void jenview_lifecycle_set_maximized(jenview_app *app, bool maximized);
void jenview_lifecycle_minimize(jenview_app *app);
bool jenview_lifecycle_set_icon_file(jenview_app *app, const char *file_path);
bool jenview_lifecycle_set_icon_mem(jenview_app *app, const void *data, size_t size);
void jenview_lifecycle_set_devtools(jenview_app *app, bool enabled);
void jenview_lifecycle_set_external_links(jenview_app *app, bool enabled);
bool jenview_lifecycle_open_url(jenview_app *app, const char *url);

bool jenview_lifecycle_dialog_open_file(
        jenview_app *app,
        const char *title,
        const char *filter,
        char *out_path,
        size_t out_size
);
bool jenview_lifecycle_dialog_save_file(
        jenview_app *app,
        const char *title,
        const char *default_name,
        const char *filter,
        char *out_path,
        size_t out_size
);
bool jenview_lifecycle_dialog_pick_folder(
        jenview_app *app,
        const char *title,
        char *out_path,
        size_t out_size
);


bool jenview_assets_bind_file(
        jenview_app *app,
        const char *file_path,
        const char *route,
        const char *mime_type
);
bool jenview_assets_bind_mem(
        jenview_app *app,
        const void *data,
        size_t size,
        const char *route,
        const char *mime_type
);
bool jenview_assets_resolve(const char *uri, jenview_os_asset *out_asset, void *user_data);
const char *jenview_assets_get_entry_route(const jenview_app *app);
void jenview_assets_destroy(jenview_app *app);


bool jenview_bridge_bind_callback(
        jenview_app *app,
        const char *name,
        jenview_callback_fn fn,
        void *user_data
);
bool jenview_bridge_bind_invoke(
        jenview_app *app,
        const char *name,
        jenview_invoke_fn fn,
        void *user_data
);
void jenview_bridge_reply(jenview_app *app, const char *req_id, bool ok, const char *payload);
void jenview_bridge_dispatch(const char *message, void *user_data);
void jenview_bridge_eval(jenview_app *app, const char *script);
void jenview_bridge_call(jenview_app *app, const char *fn_name, const char *arg);
void jenview_bridge_destroy(jenview_app *app);




#endif
