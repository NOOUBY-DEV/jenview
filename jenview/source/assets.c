#include "internal.h"




static bool equals_ignore_case(const char *a, const char *b)
{
        while (*a != '\0' && *b != '\0')
        {
                if (jenview_sys_tolower(*a) != jenview_sys_tolower(*b))
                {
                        return false;
                }

                a++;
                b++;
        }

        return *a == *b;
}


static const char *guess_mime_type(const char *path)
{
        static const char *DEFAULT_MIME = "application/octet-stream";

        const char *slash = jenview_sys_strrchr(path, '/');
        const char *backslash = jenview_sys_strrchr(path, '\\');
        const char *base = path;

        if (slash && slash + 1 > base)
        {
                base = slash + 1;
        }

        if (backslash && backslash + 1 > base)
        {
                base = backslash + 1;
        }

        const char *ext = jenview_sys_strrchr(base, '.');
        if (!ext)
        {
                return DEFAULT_MIME;
        }

        if (equals_ignore_case(ext, ".html") || equals_ignore_case(ext, ".htm"))
        {
                return "text/html";
        }
        if (equals_ignore_case(ext, ".css"))
        {
                return "text/css";
        }
        if (equals_ignore_case(ext, ".js") || equals_ignore_case(ext, ".mjs"))
        {
                return "text/javascript";
        }
        if (equals_ignore_case(ext, ".json"))
        {
                return "application/json";
        }
        if (equals_ignore_case(ext, ".svg"))
        {
                return "image/svg+xml";
        }
        if (equals_ignore_case(ext, ".png"))
        {
                return "image/png";
        }
        if (equals_ignore_case(ext, ".jpg") || equals_ignore_case(ext, ".jpeg"))
        {
                return "image/jpeg";
        }
        if (equals_ignore_case(ext, ".gif"))
        {
                return "image/gif";
        }
        if (equals_ignore_case(ext, ".webp"))
        {
                return "image/webp";
        }
        if (equals_ignore_case(ext, ".ico"))
        {
                return "image/x-icon";
        }
        if (equals_ignore_case(ext, ".wasm"))
        {
                return "application/wasm";
        }
        if (equals_ignore_case(ext, ".woff"))
        {
                return "font/woff";
        }
        if (equals_ignore_case(ext, ".woff2"))
        {
                return "font/woff2";
        }
        if (equals_ignore_case(ext, ".ttf"))
        {
                return "font/ttf";
        }
        if (equals_ignore_case(ext, ".xml"))
        {
                return "application/xml";
        }
        if (equals_ignore_case(ext, ".txt"))
        {
                return "text/plain";
        }

        return DEFAULT_MIME;
}


static char *normalize_route(const char *route)
{
        size_t len = jenview_sys_strlen(route);
        bool has_slash = (route[0] == '/');
        size_t total = has_slash ? len : len + 1;

        char *out = jenview_sys_malloc(total + 1);
        if (!out)
        {
                return NULL;
        }

        if (has_slash)
        {
                jenview_sys_memcpy(out, route, len);
        }
        else
        {
                out[0] = '/';
                jenview_sys_memcpy(out + 1, route, len);
        }

        out[total] = '\0';
        return out;
}


static const char *extract_route(const char *uri, size_t *out_len)
{
        const char *scheme_sep = jenview_sys_strstr(uri, "://");
        const char *after_scheme = scheme_sep ? scheme_sep + 3 : uri;
        const char *path = NULL;

        for (const char *p = after_scheme; *p != '\0'; p++)
        {
                if (*p == '/')
                {
                        path = p;
                        break;
                }

                if (*p == '?' || *p == '#')
                {
                        break;
                }
        }

        if (!path)
        {
                *out_len = 1;
                return "/";
        }

        size_t len = 0;

        while (path[len] != '\0' && path[len] != '?' && path[len] != '#')
        {
                len++;
        }

        *out_len = len;
        return path;
}


static bool ensure_capacity(jenview_app *app)
{
        static const size_t INITIAL_CAPACITY = 8;

        if (app->asset_count < app->asset_capacity)
        {
                return true;
        }

        size_t new_capacity = app->asset_capacity == 0
                ? INITIAL_CAPACITY
                : app->asset_capacity * 2;

        if (new_capacity <= app->asset_capacity)
        {
                return false;
        }

        jenview_asset *new_items = jenview_sys_realloc(
                app->assets,
                new_capacity * sizeof(jenview_asset)
        );
        if (!new_items)
        {
                return false;
        }

        app->assets = new_items;
        app->asset_capacity = new_capacity;

        return true;
}




static int hex_digit_value(char ch)
{
        if (ch >= '0' && ch <= '9')
        {
                return ch - '0';
        }
        if (ch >= 'a' && ch <= 'f')
        {
                return 10 + (ch - 'a');
        }
        if (ch >= 'A' && ch <= 'F')
        {
                return 10 + (ch - 'A');
        }

        return -1;
}


static bool route_matches_decoded(const char *bound_route, const char *uri_route, size_t uri_len)
{
        size_t i = 0;
        size_t j = 0;

        while (i < uri_len)
        {
                unsigned char ch = (unsigned char)uri_route[i];

                if (ch == '%' && i + 2 < uri_len)
                {
                        int hi = hex_digit_value(uri_route[i + 1]);
                        int lo = hex_digit_value(uri_route[i + 2]);

                        if (hi >= 0 && lo >= 0)
                        {
                                unsigned char decoded = (unsigned char)((hi << 4) | lo);
                                if (decoded == '\0')
                                {
                                        return false;
                                }

                                if ((unsigned char)bound_route[j] != decoded)
                                {
                                        return false;
                                }

                                i += 3;
                                j += 1;
                                continue;
                        }
                }

                if ((unsigned char)bound_route[j] != ch)
                {
                        return false;
                }

                i += 1;
                j += 1;
        }

        return bound_route[j] == '\0';
}


static bool store_asset(
        jenview_app *app,
        unsigned char *data,
        size_t size,
        const char *route,
        const char *mime_hint,
        const char *mime_type
)
{
        char *norm_route = normalize_route(route);
        if (!norm_route)
        {
                jenview_sys_set_error("out of memory");
                jenview_sys_free(data);
                return false;
        }

        const char *final_mime = (mime_type && mime_type[0] != '\0')
                ? mime_type
                : guess_mime_type(mime_hint);

        char *mime_copy = jenview_sys_strdup(final_mime);
        if (!mime_copy)
        {
                jenview_sys_set_error("out of memory");
                jenview_sys_free(norm_route);
                jenview_sys_free(data);
                return false;
        }

        for (size_t i = 0; i < app->asset_count; i++)
        {
                if (jenview_sys_strcmp(app->assets[i].route, norm_route) == 0)
                {
                        jenview_sys_free(norm_route);
                        jenview_sys_free(app->assets[i].mime_type);
                        jenview_sys_free(app->assets[i].data);

                        app->assets[i].mime_type = mime_copy;
                        app->assets[i].data = data;
                        app->assets[i].size = size;
                        return true;
                }
        }

        if (!ensure_capacity(app))
        {
                jenview_sys_set_error("out of memory");
                jenview_sys_free(mime_copy);
                jenview_sys_free(norm_route);
                jenview_sys_free(data);
                return false;
        }

        jenview_asset *slot = &app->assets[app->asset_count++];
        slot->route = norm_route;
        slot->mime_type = mime_copy;
        slot->data = data;
        slot->size = size;

        return true;
}




bool jenview_assets_bind_file(
        jenview_app *app,
        const char *file_path,
        const char *route,
        const char *mime_type
)
{
        static const size_t MAX_ASSET_SIZE = 64 * 1024 * 1024;

        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!file_path || !route)
        {
                jenview_sys_set_error("invalid file path or route");
                return false;
        }

        unsigned char *data = NULL;
        size_t size = 0;

        if (!jenview_sys_read_file(file_path, MAX_ASSET_SIZE, &data, &size))
        {
                jenview_sys_set_error("failed to read asset file (missing, unreadable, or exceeds 64 MiB)");
                return false;
        }

        return store_asset(app, data, size, route, file_path, mime_type);
}


bool jenview_assets_bind_mem(
        jenview_app *app,
        const void *data,
        size_t size,
        const char *route,
        const char *mime_type
)
{
        static const size_t MAX_ASSET_SIZE = 64 * 1024 * 1024;

        if (!app || !app->is_initialized)
        {
                jenview_sys_set_error("jenview is not initialized");
                return false;
        }

        if (!route || route[0] == '\0' || (size > 0 && !data))
        {
                jenview_sys_set_error("invalid memory asset arguments");
                return false;
        }

        if (size > MAX_ASSET_SIZE)
        {
                jenview_sys_set_error("asset exceeds 64 MiB limit");
                return false;
        }

        unsigned char *copy = jenview_sys_malloc(size > 0 ? size : 1);
        if (!copy)
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        if (size > 0)
        {
                jenview_sys_memcpy(copy, data, size);
        }

        return store_asset(app, copy, size, route, route, mime_type);
}


bool jenview_assets_resolve(const char *uri, jenview_os_asset *out_asset, void *user_data)
{
        if (!uri || !out_asset || !user_data)
        {
                return false;
        }

        const jenview_app *app = (const jenview_app *)user_data;
        size_t route_len = 0;
        const char *route = extract_route(uri, &route_len);

        for (size_t i = 0; i < app->asset_count; i++)
        {
                const jenview_asset *asset = &app->assets[i];

                if (jenview_sys_strlen(asset->route) == route_len &&
                        jenview_sys_strncmp(asset->route, route, route_len) == 0)
                {
                        out_asset->data = asset->data;
                        out_asset->size = asset->size;
                        out_asset->mime_type = asset->mime_type;
                        return true;
                }
        }

        for (size_t i = 0; i < app->asset_count; i++)
        {
                const jenview_asset *asset = &app->assets[i];

                if (route_matches_decoded(asset->route, route, route_len))
                {
                        out_asset->data = asset->data;
                        out_asset->size = asset->size;
                        out_asset->mime_type = asset->mime_type;
                        return true;
                }
        }

        return false;
}


const char *jenview_assets_get_entry_route(const jenview_app *app)
{
        if (!app || app->asset_count == 0)
        {
                return NULL;
        }

        for (size_t i = 0; i < app->asset_count; i++)
        {
                if (jenview_sys_strcmp(app->assets[i].route, "/") == 0)
                {
                        return app->assets[i].route;
                }
        }

        return app->assets[0].route;
}


void jenview_assets_destroy(jenview_app *app)
{
        if (!app)
        {
                return;
        }

        for (size_t i = 0; i < app->asset_count; i++)
        {
                jenview_sys_free(app->assets[i].route);
                jenview_sys_free(app->assets[i].mime_type);
                jenview_sys_free(app->assets[i].data);
        }

        jenview_sys_free(app->assets);
        app->assets = NULL;
        app->asset_count = 0;
        app->asset_capacity = 0;
}
