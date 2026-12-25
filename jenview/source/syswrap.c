#include "syswrap.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>




void *jenview_sys_malloc(size_t size)
{
        return malloc(size);
}


void *jenview_sys_calloc(size_t count, size_t size)
{
        return calloc(count, size);
}


void *jenview_sys_realloc(void *ptr, size_t size)
{
        return realloc(ptr, size);
}


void jenview_sys_free(void *ptr)
{
        free(ptr);
}


void *jenview_sys_memcpy(void *dst, const void *src, size_t size)
{
        return memcpy(dst, src, size);
}




size_t jenview_sys_strlen(const char *str)
{
        return strlen(str);
}


int jenview_sys_strcmp(const char *a, const char *b)
{
        return strcmp(a, b);
}


int jenview_sys_strncmp(const char *a, const char *b, size_t n)
{
        return strncmp(a, b, n);
}


const char *jenview_sys_strchr(const char *str, int ch)
{
        return strchr(str, ch);
}


const char *jenview_sys_strrchr(const char *str, int ch)
{
        return strrchr(str, ch);
}


const char *jenview_sys_strstr(const char *haystack, const char *needle)
{
        return strstr(haystack, needle);
}


char *jenview_sys_strdup(const char *src)
{
        if (!src)
        {
                return NULL;
        }

        size_t len = strlen(src);
        char *copy = malloc(len + 1);
        if (!copy)
        {
                return NULL;
        }

        memcpy(copy, src, len + 1);
        return copy;
}


int jenview_sys_tolower(int ch)
{
        return tolower((unsigned char)ch);
}




bool jenview_sys_read_file(
        const char *path,
        size_t max_size,
        unsigned char **out_data,
        size_t *out_size
)
{
        if (!path || !out_data || !out_size)
        {
                return false;
        }

        FILE *file = fopen(path, "rb");
        if (!file)
        {
                return false;
        }

        if (fseek(file, 0, SEEK_END) != 0)
        {
                fclose(file);
                return false;
        }

        long length = ftell(file);
        if (length < 0 || (size_t)length > max_size)
        {
                fclose(file);
                return false;
        }

        if (fseek(file, 0, SEEK_SET) != 0)
        {
                fclose(file);
                return false;
        }

        size_t size = (size_t)length;
        unsigned char *buffer = malloc(size > 0 ? size : 1);
        if (!buffer)
        {
                fclose(file);
                return false;
        }

        if (size > 0 && fread(buffer, 1, size, file) != size)
        {
                free(buffer);
                fclose(file);
                return false;
        }

        fclose(file);
        *out_data = buffer;
        *out_size = size;

        return true;
}




static _Thread_local char g_last_error[256] = { 0 };


void jenview_sys_set_error(const char *message)
{
        if (!message || message[0] == '\0')
        {
                g_last_error[0] = '\0';
                return;
        }

        size_t len = strlen(message);
        if (len >= sizeof(g_last_error))
        {
                len = sizeof(g_last_error) - 1;
        }

        memcpy(g_last_error, message, len);
        g_last_error[len] = '\0';
}


void jenview_sys_clear_error(void)
{
        g_last_error[0] = '\0';
}


const char *jenview_sys_get_error(void)
{
        return g_last_error;
}
