#ifndef JENVIEW_H
#define JENVIEW_H

#include <stdbool.h>
#include <stddef.h>




typedef void (*jenview_callback_fn)(const char *arg, void *user_data);
typedef void (*jenview_dispatch_fn)(void *user_data);




bool jenview_init(const char *title, int width, int height);
void jenview_destroy(void);

bool jenview_bindfile(const char *file_path, const char *route, const char *mime_type);
bool jenview_bindmem(const void *data, size_t size, const char *route, const char *mime_type);
bool jenview_bindcallback(const char *name, jenview_callback_fn fn, void *user_data);

void jenview_eval(const char *script);
void jenview_call(const char *fn_name, const char *arg);

void jenview_run(void);
void jenview_stop(void);
bool jenview_dispatch(jenview_dispatch_fn fn, void *user_data);

void jenview_navigate(const char *url);
void jenview_set_title(const char *title);
void jenview_set_size(int width, int height);




#endif
