#ifndef JENVIEW_SYSWRAP_H
#define JENVIEW_SYSWRAP_H

#include <stdbool.h>
#include <stddef.h>




void *jenview_sys_malloc(size_t size);
void *jenview_sys_calloc(size_t count, size_t size);
void *jenview_sys_realloc(void *ptr, size_t size);
void jenview_sys_free(void *ptr);
void *jenview_sys_memcpy(void *dst, const void *src, size_t size);


size_t jenview_sys_strlen(const char *str);
int jenview_sys_strcmp(const char *a, const char *b);
int jenview_sys_strncmp(const char *a, const char *b, size_t n);
const char *jenview_sys_strchr(const char *str, int ch);
const char *jenview_sys_strrchr(const char *str, int ch);
const char *jenview_sys_strstr(const char *haystack, const char *needle);
char *jenview_sys_strdup(const char *src);
int jenview_sys_tolower(int ch);


bool jenview_sys_read_file(
        const char *path,
        size_t max_size,
        unsigned char **out_data,
        size_t *out_size
);


void jenview_sys_set_error(const char *message);
void jenview_sys_clear_error(void);
const char *jenview_sys_get_error(void);




#endif
