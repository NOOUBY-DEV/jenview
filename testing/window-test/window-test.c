#include "../../jenview/source/os-bindings/os-bindings.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>




typedef struct test_asset
{
        const char *uri;
        const char *path;
        const char *mime_type;
        unsigned char *data;
        size_t size;
} test_asset;


typedef struct test_asset_table
{
        test_asset *items;
        size_t count;
} test_asset_table;




static bool load_file(const char *path, unsigned char **out_data, size_t *out_size)
{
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
        if (length < 0)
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


static void free_assets(test_asset *items, size_t count)
{
        for (size_t i = 0; i < count; i++)
        {
                free(items[i].data);
                items[i].data = NULL;
                items[i].size = 0;
        }
}


static bool on_asset(const char *uri, jenview_os_asset *out_asset, void *user_data)
{
        const test_asset_table *table = (const test_asset_table *)user_data;

        for (size_t i = 0; i < table->count; i++)
        {
                if (strcmp(uri, table->items[i].uri) == 0)
                {
                        out_asset->data = table->items[i].data;
                        out_asset->size = table->items[i].size;
                        out_asset->mime_type = table->items[i].mime_type;
                        return true;
                }
        }

        return false;
}


static void on_message(const char *message, void *user_data)
{
        (void)user_data;

        printf("js -> c: %s\n", message);
}




int main(void)
{
        static const char *WINDOW_TITLE = "jenview window test";
        static const int WINDOW_WIDTH = 800;
        static const int WINDOW_HEIGHT = 600;
        static const char *URI_SCHEME = "app";

        test_asset assets[] =
        {
                {
                        .uri = "app://localhost/index.html",
                        .path = "testing/window-test/ui/index.html",
                        .mime_type = "text/html"
                },
                {
                        .uri = "app://localhost/style.css",
                        .path = "testing/window-test/ui/style.css",
                        .mime_type = "text/css"
                },
                {
                        .uri = "app://localhost/script.js",
                        .path = "testing/window-test/ui/script.js",
                        .mime_type = "text/javascript"
                }
        };

        size_t asset_count = sizeof(assets) / sizeof(assets[0]);

        for (size_t i = 0; i < asset_count; i++)
        {
                if (!load_file(assets[i].path, &assets[i].data, &assets[i].size))
                {
                        fprintf(stderr, "failed to load %s\n", assets[i].path);
                        free_assets(assets, asset_count);
                        return 1;
                }
        }

        test_asset_table table =
        {
                .items = assets,
                .count = asset_count
        };

        jenview_os_config config =
        {
                .title = WINDOW_TITLE,
                .width = WINDOW_WIDTH,
                .height = WINDOW_HEIGHT,
                .uri_scheme = URI_SCHEME,
                .asset_cb = on_asset,
                .message_cb = on_message,
                .user_data = &table
        };

        jenview_os_state *os = jenview_os_create(&config);
        if (!os)
        {
                fprintf(stderr, "failed to create window\n");
                free_assets(assets, asset_count);
                return 1;
        }

        jenview_os_navigate(os, assets[0].uri);
        jenview_os_run(os);
        jenview_os_destroy(os);
        free_assets(assets, asset_count);

        return 0;
}
