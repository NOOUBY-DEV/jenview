#include "internal.h"




static bool ensure_invoke_capacity(jenview_app *app)
{
        static const size_t INITIAL_CAPACITY = 8;

        if (app->invoke_count < app->invoke_capacity)
        {
                return true;
        }

        size_t new_capacity = app->invoke_capacity == 0
                ? INITIAL_CAPACITY
                : app->invoke_capacity * 2;

        if (new_capacity <= app->invoke_capacity)
        {
                return false;
        }

        jenview_invoke *new_items = jenview_sys_realloc(
                app->invokes,
                new_capacity * sizeof(jenview_invoke)
        );
        if (!new_items)
        {
                return false;
        }

        app->invokes = new_items;
        app->invoke_capacity = new_capacity;

        return true;
}


static bool ensure_capacity(jenview_app *app)
{
        static const size_t INITIAL_CAPACITY = 8;

        if (app->callback_count < app->callback_capacity)
        {
                return true;
        }

        size_t new_capacity = app->callback_capacity == 0
                ? INITIAL_CAPACITY
                : app->callback_capacity * 2;

        if (new_capacity <= app->callback_capacity)
        {
                return false;
        }

        jenview_callback *new_items = jenview_sys_realloc(
                app->callbacks,
                new_capacity * sizeof(jenview_callback)
        );
        if (!new_items)
        {
                return false;
        }

        app->callbacks = new_items;
        app->callback_capacity = new_capacity;

        return true;
}


static size_t escaped_js_length(const char *str)
{
        size_t len = 0;

        for (size_t i = 0; str[i] != '\0'; i++)
        {
                unsigned char ch = (unsigned char)str[i];

                if (ch == '\\' || ch == '"' || ch == '\n' || ch == '\r' || ch == '\t')
                {
                        len += 2;
                }
                else if (ch < 0x20)
                {
                        len += 4;
                }
                else
                {
                        len += 1;
                }
        }

        return len;
}


static char *write_escaped_js(char *dst, const char *str)
{
        static const char HEX_DIGITS[] = "0123456789abcdef";

        for (size_t i = 0; str[i] != '\0'; i++)
        {
                unsigned char ch = (unsigned char)str[i];

                if (ch == '\\')
                {
                        *dst++ = '\\';
                        *dst++ = '\\';
                }
                else if (ch == '"')
                {
                        *dst++ = '\\';
                        *dst++ = '"';
                }
                else if (ch == '\n')
                {
                        *dst++ = '\\';
                        *dst++ = 'n';
                }
                else if (ch == '\r')
                {
                        *dst++ = '\\';
                        *dst++ = 'r';
                }
                else if (ch == '\t')
                {
                        *dst++ = '\\';
                        *dst++ = 't';
                }
                else if (ch < 0x20)
                {
                        *dst++ = '\\';
                        *dst++ = 'x';
                        *dst++ = HEX_DIGITS[(ch >> 4) & 0x0f];
                        *dst++ = HEX_DIGITS[ch & 0x0f];
                }
                else
                {
                        *dst++ = (char)ch;
                }
        }

        return dst;
}




bool jenview_bridge_bind_callback(
        jenview_app *app,
        const char *name,
        jenview_callback_fn fn,
        void *user_data
)
{
        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!name || name[0] == '\0' || !fn)
        {
                jenview_sys_set_error("invalid callback name or function");
                return false;
        }

        if (jenview_sys_strchr(name, '\n') != NULL || jenview_sys_strchr(name, '\r') != NULL)
        {
                jenview_sys_set_error("callback name cannot contain newline characters");
                return false;
        }

        for (size_t i = 0; i < app->callback_count; i++)
        {
                if (jenview_sys_strcmp(app->callbacks[i].name, name) == 0)
                {
                        app->callbacks[i].fn = fn;
                        app->callbacks[i].user_data = user_data;
                        return true;
                }
        }

        if (!ensure_capacity(app))
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        char *name_copy = jenview_sys_strdup(name);
        if (!name_copy)
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        jenview_callback *slot = &app->callbacks[app->callback_count++];
        slot->name = name_copy;
        slot->fn = fn;
        slot->user_data = user_data;

        return true;
}


bool jenview_bridge_bind_invoke(
        jenview_app *app,
        const char *name,
        jenview_invoke_fn fn,
        void *user_data
)
{
        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!name || name[0] == '\0' || !fn)
        {
                jenview_sys_set_error("invalid invoke handler name or function");
                return false;
        }

        if (jenview_sys_strchr(name, '\n') != NULL || jenview_sys_strchr(name, '\r') != NULL)
        {
                jenview_sys_set_error("invoke handler name cannot contain newline characters");
                return false;
        }

        for (size_t i = 0; i < app->invoke_count; i++)
        {
                if (jenview_sys_strcmp(app->invokes[i].name, name) == 0)
                {
                        app->invokes[i].fn = fn;
                        app->invokes[i].user_data = user_data;
                        return true;
                }
        }

        if (!ensure_invoke_capacity(app))
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        char *name_copy = jenview_sys_strdup(name);
        if (!name_copy)
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        jenview_invoke *slot = &app->invokes[app->invoke_count++];
        slot->name = name_copy;
        slot->fn = fn;
        slot->user_data = user_data;

        return true;
}


void jenview_bridge_reply(jenview_app *app, const char *req_id, bool ok, const char *payload)
{
        static const char *PREFIX = "(function(){var r=window[\"__jenview_reply\"];if(typeof r===\"function\"){r(\"";
        static const char *MID_OK = "\",true,\"";
        static const char *MID_ERR = "\",false,\"";
        static const char *SUFFIX = "\");}})();";

        if (!app || !app->is_initialized || !req_id || req_id[0] == '\0')
        {
                return;
        }

        const char *mid = ok ? MID_OK : MID_ERR;
        const char *safe_payload = payload ? payload : "";

        size_t prefix_len = jenview_sys_strlen(PREFIX);
        size_t mid_len = jenview_sys_strlen(mid);
        size_t suffix_len = jenview_sys_strlen(SUFFIX);
        size_t id_esc_len = escaped_js_length(req_id);
        size_t payload_esc_len = escaped_js_length(safe_payload);

        size_t total_len = prefix_len + id_esc_len + mid_len + payload_esc_len + suffix_len;
        char *script = jenview_sys_malloc(total_len + 1);
        if (!script)
        {
                return;
        }

        char *cursor = script;

        jenview_sys_memcpy(cursor, PREFIX, prefix_len);
        cursor += prefix_len;

        cursor = write_escaped_js(cursor, req_id);

        jenview_sys_memcpy(cursor, mid, mid_len);
        cursor += mid_len;

        cursor = write_escaped_js(cursor, safe_payload);

        jenview_sys_memcpy(cursor, SUFFIX, suffix_len);
        cursor += suffix_len;

        *cursor = '\0';

        jenview_os_eval_js(app->os, script);
        jenview_sys_free(script);
}


static void dispatch_invoke(jenview_app *app, const char *message)
{
        const char *id_start = message + 1;
        const char *id_end = jenview_sys_strchr(id_start, '\n');
        if (!id_end || id_end == id_start)
        {
                return;
        }

        size_t id_len = (size_t)(id_end - id_start);
        char stack_id[64];
        char *req_id = stack_id;
        bool heap_id = false;

        if (id_len >= sizeof(stack_id))
        {
                req_id = jenview_sys_malloc(id_len + 1);
                if (!req_id)
                {
                        return;
                }
                heap_id = true;
        }

        jenview_sys_memcpy(req_id, id_start, id_len);
        req_id[id_len] = '\0';

        const char *name_start = id_end + 1;
        const char *name_end = jenview_sys_strchr(name_start, '\n');
        size_t name_len = name_end ? (size_t)(name_end - name_start) : jenview_sys_strlen(name_start);
        const char *arg = name_end ? (name_end + 1) : "";

        for (size_t i = 0; i < app->invoke_count; i++)
        {
                const jenview_invoke *inv = &app->invokes[i];

                if (jenview_sys_strlen(inv->name) == name_len &&
                        jenview_sys_strncmp(inv->name, name_start, name_len) == 0)
                {
                        jenview_invoke_fn fn = inv->fn;
                        void *cb_user_data = inv->user_data;
                        fn(req_id, arg, cb_user_data);

                        if (heap_id)
                        {
                                jenview_sys_free(req_id);
                        }
                        return;
                }
        }

        jenview_bridge_reply(app, req_id, false, "Unknown invoke handler");

        if (heap_id)
        {
                jenview_sys_free(req_id);
        }
}


void jenview_bridge_dispatch(const char *message, void *user_data)
{
        if (!message || !user_data)
        {
                return;
        }

        jenview_app *app = (jenview_app *)user_data;

        if (message[0] == '\r')
        {
                dispatch_invoke(app, message);
                return;
        }

        const char *sep = jenview_sys_strchr(message, '\n');
        size_t name_len = sep ? (size_t)(sep - message) : jenview_sys_strlen(message);
        const char *arg = sep ? (sep + 1) : "";

        for (size_t i = 0; i < app->callback_count; i++)
        {
                const jenview_callback *cb = &app->callbacks[i];

                if (jenview_sys_strlen(cb->name) == name_len &&
                        jenview_sys_strncmp(cb->name, message, name_len) == 0)
                {
                        jenview_callback_fn fn = cb->fn;
                        void *cb_user_data = cb->user_data;
                        fn(arg, cb_user_data);
                        return;
                }
        }
}


void jenview_bridge_eval(jenview_app *app, const char *script)
{
        if (!app || !app->is_initialized || !script)
        {
                return;
        }

        jenview_os_eval_js(app->os, script);
}


void jenview_bridge_call(jenview_app *app, const char *fn_name, const char *arg)
{
        static const char *PREFIX = "(function(){var f=window[\"";
        static const char *MIDDLE = "\"];if(typeof f===\"function\"){f(\"";
        static const char *SUFFIX = "\");}})();";

        if (!app || !app->is_initialized || !fn_name || fn_name[0] == '\0')
        {
                return;
        }

        const char *safe_arg = arg ? arg : "";

        size_t prefix_len = jenview_sys_strlen(PREFIX);
        size_t middle_len = jenview_sys_strlen(MIDDLE);
        size_t suffix_len = jenview_sys_strlen(SUFFIX);
        size_t name_esc_len = escaped_js_length(fn_name);
        size_t arg_esc_len = escaped_js_length(safe_arg);

        size_t total_len = prefix_len + name_esc_len + middle_len + arg_esc_len + suffix_len;
        char *script = jenview_sys_malloc(total_len + 1);
        if (!script)
        {
                return;
        }

        char *cursor = script;

        jenview_sys_memcpy(cursor, PREFIX, prefix_len);
        cursor += prefix_len;

        cursor = write_escaped_js(cursor, fn_name);

        jenview_sys_memcpy(cursor, MIDDLE, middle_len);
        cursor += middle_len;

        cursor = write_escaped_js(cursor, safe_arg);

        jenview_sys_memcpy(cursor, SUFFIX, suffix_len);
        cursor += suffix_len;

        *cursor = '\0';

        jenview_os_eval_js(app->os, script);
        jenview_sys_free(script);
}


void jenview_bridge_destroy(jenview_app *app)
{
        if (!app)
        {
                return;
        }

        for (size_t i = 0; i < app->callback_count; i++)
        {
                jenview_sys_free(app->callbacks[i].name);
        }

        jenview_sys_free(app->callbacks);
        app->callbacks = NULL;
        app->callback_count = 0;
        app->callback_capacity = 0;

        for (size_t i = 0; i < app->invoke_count; i++)
        {
                jenview_sys_free(app->invokes[i].name);
        }

        jenview_sys_free(app->invokes);
        app->invokes = NULL;
        app->invoke_count = 0;
        app->invoke_capacity = 0;
}
