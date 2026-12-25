#ifndef JENVIEW_H
#define JENVIEW_H

#include <stdbool.h>
#include <stddef.h>




typedef void (*jenview_callback_fn)(const char *arg, void *user_data);
typedef void (*jenview_invoke_fn)(const char *req_id, const char *arg, void *user_data);
typedef void (*jenview_dispatch_fn)(void *user_data);
typedef void (*jenview_ready_fn)(void *user_data);
typedef bool (*jenview_close_fn)(void *user_data);




bool jenview_init(const char *title, int width, int height);
void jenview_destroy(void);
const char *jenview_last_error(void);

bool jenview_bindfile(const char *file_path, const char *route, const char *mime_type);
bool jenview_bindmem(const void *data, size_t size, const char *route, const char *mime_type);
bool jenview_bindcallback(const char *name, jenview_callback_fn fn, void *user_data);
bool jenview_bindinvoke(const char *name, jenview_invoke_fn fn, void *user_data);

void jenview_resolve(const char *req_id, const char *result);
void jenview_reject(const char *req_id, const char *error);
void jenview_eval(const char *script);
void jenview_call(const char *fn_name, const char *arg);

void jenview_run(void);
void jenview_stop(void);
bool jenview_dispatch(jenview_dispatch_fn fn, void *user_data);

void jenview_on_ready(jenview_ready_fn fn, void *user_data);
void jenview_on_close(jenview_close_fn fn, void *user_data);

void jenview_navigate(const char *url);
void jenview_set_title(const char *title);
void jenview_set_size(int width, int height);
void jenview_set_min_size(int width, int height);
void jenview_set_max_size(int width, int height);
void jenview_set_resizable(bool resizable);
void jenview_set_fullscreen(bool fullscreen);
void jenview_set_maximized(bool maximized);
void jenview_minimize(void);
bool jenview_set_icon_file(const char *file_path);
bool jenview_set_icon_mem(const void *data, size_t size);
void jenview_set_devtools(bool enabled);
void jenview_set_external_links(bool enabled);
bool jenview_open_url(const char *url);

bool jenview_dialog_open_file(
        const char *title,
        const char *filter,
        char *out_path,
        size_t out_size
);
bool jenview_dialog_save_file(
        const char *title,
        const char *default_name,
        const char *filter,
        char *out_path,
        size_t out_size
);
bool jenview_dialog_pick_folder(
        const char *title,
        char *out_path,
        size_t out_size
);




#define JENVIEW_ASSET_DATA(name) (jenview_asset_##name##_data)
#define JENVIEW_ASSET_SIZE(name) (jenview_asset_##name##_size)
#define JENVIEW_ASSET_STR(name)  ((const char *)jenview_asset_##name##_data)
#define JENVIEW_BIND_ASSET(name, route, mime) \
        jenview_bindmem(jenview_asset_##name##_data, jenview_asset_##name##_size, (route), (mime))
#define JENVIEW_SET_ICON_ASSET(name) \
        jenview_set_icon_mem(jenview_asset_##name##_data, jenview_asset_##name##_size)

#if defined(__has_include)
#if __has_include("../../build/generated/jenview_assets.h")
#include "../../build/generated/jenview_assets.h" // IWYU pragma: export
#endif
#if __has_include("../../build/generated/baked_test_assets.h")
#include "../../build/generated/baked_test_assets.h" // IWYU pragma: export
#endif
#if __has_include("../../build/generated/celebration_assets.h")
#include "../../build/generated/celebration_assets.h" // IWYU pragma: export
#endif
#endif




#endif
