#ifndef JENVIEW_OS_BINDINGS_H
#define JENVIEW_OS_BINDINGS_H

#include <stddef.h>
#include <stdbool.h>




typedef struct jenview_os_state jenview_os_state;


typedef struct jenview_os_asset
{
        const void *data;
        size_t size;
        const char *mime_type;
} jenview_os_asset;


typedef bool (*jenview_os_asset_fn)(const char *uri, jenview_os_asset *out_asset, void *user_data);
typedef void (*jenview_os_message_fn)(const char *message, void *user_data);
typedef void (*jenview_os_dispatch_fn)(void *user_data);
typedef void (*jenview_os_ready_fn)(void *user_data);
typedef bool (*jenview_os_close_fn)(void *user_data);


typedef struct jenview_os_config
{
        const char *title;
        int width;
        int height;
        const char *uri_scheme;
        jenview_os_asset_fn asset_cb;
        jenview_os_message_fn message_cb;
        jenview_os_ready_fn ready_cb;
        jenview_os_close_fn close_cb;
        void *user_data;
} jenview_os_config;




jenview_os_state *jenview_os_create(const jenview_os_config *config);
void jenview_os_destroy(jenview_os_state *os);

void jenview_os_run(jenview_os_state *os);
void jenview_os_stop(jenview_os_state *os);
bool jenview_os_dispatch(jenview_os_state *os, jenview_os_dispatch_fn fn, void *user_data);

void jenview_os_navigate(jenview_os_state *os, const char *url);
void jenview_os_eval_js(jenview_os_state *os, const char *script);

void jenview_os_set_title(jenview_os_state *os, const char *title);
void jenview_os_set_size(jenview_os_state *os, int width, int height);
void jenview_os_set_min_size(jenview_os_state *os, int width, int height);
void jenview_os_set_max_size(jenview_os_state *os, int width, int height);
void jenview_os_set_resizable(jenview_os_state *os, bool resizable);
void jenview_os_set_fullscreen(jenview_os_state *os, bool fullscreen);
void jenview_os_set_maximized(jenview_os_state *os, bool maximized);
void jenview_os_minimize(jenview_os_state *os);
bool jenview_os_set_icon_mem(jenview_os_state *os, const void *data, size_t size);
void jenview_os_set_devtools(jenview_os_state *os, bool enabled);
void jenview_os_set_external_links(jenview_os_state *os, bool enabled);
bool jenview_os_open_url(jenview_os_state *os, const char *url);

bool jenview_os_dialog_open_file(
        jenview_os_state *os,
        const char *title,
        const char *filter,
        char *out_path,
        size_t out_size
);
bool jenview_os_dialog_save_file(
        jenview_os_state *os,
        const char *title,
        const char *default_name,
        const char *filter,
        char *out_path,
        size_t out_size
);
bool jenview_os_dialog_pick_folder(
        jenview_os_state *os,
        const char *title,
        char *out_path,
        size_t out_size
);




#endif
