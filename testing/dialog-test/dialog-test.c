#include "../../jenview/include/jenview.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>




static void on_open_file(const char *req_id, const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        char path[4096];
        if (jenview_dialog_open_file(
                "Open File",
                "Code & Text|*.c;*.h;*.html;*.css;*.js;*.md;*.txt",
                path,
                sizeof(path)
        ))
        {
                jenview_resolve(req_id, path);
        }
        else
        {
                jenview_reject(req_id, "Cancelled");
        }
}


static void on_save_file(const char *req_id, const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        char path[4096];
        if (jenview_dialog_save_file(
                "Save File",
                "notes.txt",
                "Text Files|*.txt;*.md",
                path,
                sizeof(path)
        ))
        {
                jenview_resolve(req_id, path);
        }
        else
        {
                jenview_reject(req_id, "Cancelled");
        }
}


static void on_pick_folder(const char *req_id, const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        char path[4096];
        if (jenview_dialog_pick_folder("Select Folder", path, sizeof(path)))
        {
                jenview_resolve(req_id, path);
        }
        else
        {
                jenview_reject(req_id, "Cancelled");
        }
}


static void on_quit(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        jenview_stop();
}




int main(int argc, char **argv)
{
        static const char HTML[] =
                "<!doctype html><html><head><meta charset='utf-8'>"
                "<style>"
                "body{font-family:sans-serif;background:#141820;color:#e6ebf5;padding:24px;margin:0;}"
                ".row{display:flex;flex-wrap:wrap;gap:10px;margin:16px 0;}"
                "button{background:#2a3242;color:#fff;border:1px solid #3c465c;border-radius:6px;padding:10px 16px;cursor:pointer;}"
                "button:hover{background:#3a455c;}"
                "pre{background:rgba(0,0,0,0.3);padding:14px;border-radius:8px;overflow:auto;}"
                "</style></head><body>"
                "<h1>jenview native file dialog test</h1>"
                "<p>Uses XDG Desktop Portal automatically when available (KDE, GNOME, termfilechooser, etc.), with GTK3 fallback.</p>"
                "<div class='row'>"
                "<button id='open-btn'>Open File</button>"
                "<button id='save-btn'>Save File</button>"
                "<button id='folder-btn'>Pick Folder</button>"
                "<button id='quit-btn'>Quit</button>"
                "</div>"
                "<pre id='out'>Click a button to open a native dialog...</pre>"
                "<script>"
                "const out = document.getElementById('out');"
                "async function run(name) {"
                "  out.textContent = 'Opening ' + name + ' dialog...';"
                "  try {"
                "    const path = await window.jenview_invoke(name);"
                "    out.textContent = name + ' -> ' + path;"
                "  } catch (e) {"
                "    out.textContent = name + ' -> ' + e.message;"
                "  }"
                "}"
                "document.getElementById('open-btn').onclick = () => run('open_file');"
                "document.getElementById('save-btn').onclick = () => run('save_file');"
                "document.getElementById('folder-btn').onclick = () => run('pick_folder');"
                "document.getElementById('quit-btn').onclick = () => window.jenview_call('quit');"
                "</script></body></html>";

        bool interactive = (argc > 1 && strcmp(argv[1], "--interactive") == 0);
        char path[256];

        /* Pre-init validation */
        if (jenview_dialog_open_file("Open", NULL, path, sizeof(path)) ||
                jenview_dialog_save_file("Save", "a.txt", NULL, path, sizeof(path)) ||
                jenview_dialog_pick_folder("Folder", path, sizeof(path)))
        {
                fprintf(stderr, "error: dialog calls before init should return false\n");
                return 1;
        }

        if (!jenview_init("jenview dialog test", 680, 380))
        {
                fprintf(stderr, "failed to initialize jenview\n");
                return 1;
        }

        /* Invalid buffer validation */
        if (jenview_dialog_open_file("Open", NULL, NULL, 128) ||
                jenview_dialog_open_file("Open", NULL, path, 0) ||
                jenview_dialog_save_file("Save", "a.txt", NULL, NULL, 128) ||
                jenview_dialog_save_file("Save", "a.txt", NULL, path, 0) ||
                jenview_dialog_pick_folder("Folder", NULL, 128) ||
                jenview_dialog_pick_folder("Folder", path, 0))
        {
                fprintf(stderr, "error: invalid dialog calls should return false\n");
                jenview_destroy();
                return 1;
        }

        if (interactive)
        {
                bool ok = true;
                ok = ok && jenview_bindmem(HTML, sizeof(HTML) - 1, "/", "text/html");
                ok = ok && jenview_bindinvoke("open_file", on_open_file, NULL);
                ok = ok && jenview_bindinvoke("save_file", on_save_file, NULL);
                ok = ok && jenview_bindinvoke("pick_folder", on_pick_folder, NULL);
                ok = ok && jenview_bindcallback("quit", on_quit, NULL);

                if (!ok)
                {
                        fprintf(stderr, "failed to bind dialog test assets or handlers\n");
                        jenview_destroy();
                        return 1;
                }

                jenview_run();
        }

        jenview_destroy();
        printf("dialog test passed\n");
        return 0;
}
