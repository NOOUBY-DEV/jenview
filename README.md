# jenview

![C](https://img.shields.io/badge/C-11-blue.svg)
![License](https://img.shields.io/badge/License-GPLv3-lightgrey.svg)
![Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20macOS%20%7C%20Windows-informational.svg)

A minimal webview library for pure-C developers.


<img width="1152" height="821" alt="jenview-celebration" src="https://github.com/user-attachments/assets/6dd4c34c-f748-44e1-82b7-66990b23df2c" />


---


**jenview** lets you build native desktop applications using C11 for the backend and standard HTML, CSS, and JavaScript for the UI. It is designed around a direct clone-and-build workflow with a small, self-contained C API and no external framework overhead.

> **AI Disclaimer**
>
> This project is fully written in AI, if you don't like it, then don't use it and do not complain. But to those who are skeptical, AI is not a slop faucet, it is a tool to build useful things (eg. boilerplate code), and it can be done well with the right engineering mindset and awareness.

---

## Contents

- [Features](#features)
- [Platform Support](#platform-support)
- [Quick Start](#quick-start)
- [Makefile Targets](#makefile-targets)
- [Minimal Example](#minimal-example)
- [Baking Assets Into the Binary](#baking-assets-into-the-binary)
- [C API Reference](#c-api-reference)
- [Frontend Integration (HTML, CSS, JS)](#frontend-integration-html-css-js)
- [License](#license)

---

## Features

- **Pure C11 API** — Clean, self-contained C11 API in a single public header (`jenview.h`), zero third-party runtime dependencies beyond the system webview.
- **In-Memory Asset Serving & Compile-Time Baking** — Bind local files (`jenview_bindfile`) or bake `source/ui/` directly into your final executable using only `jenview.h` for single-binary apps with zero external files.
- **Bidirectional JS/C Bridge** — Call C one-way (`window.jenview_call`), await Promise-based replies (`window.jenview_invoke`), and invoke JavaScript functions from C with safe string escaping.
- **Zero-Ceremony Workflow** — Clone the repository, run `make init`, write C in `source/`, and build directly into a native binary.

---

## Platform Support

| Platform | Status | Backend | Requirements |
| :--- | :--- | :--- | :--- |
| **Linux** | Supported & Tested | GTK3 + WebKitGTK 4.1 | `gcc`/`clang`, `make`, `pkg-config`, `webkit2gtk-4.1` |
| **Windows** | Implemented (untested on hardware) | Win32 + Edge WebView2 | `gcc`/`clang` (MinGW/MSYS2 or `zig cc`), `make`, Edge WebView2 Runtime (preinstalled on Win 10/11) |
| **macOS** | Implemented (untested on hardware) | Cocoa + WKWebView | Xcode Command Line Tools (`clang`, `make`) |

### Installing Linux Dependencies

```sh
# Debian / Ubuntu
sudo apt install build-essential pkg-config libwebkit2gtk-4.1-dev

# Fedora
sudo dnf install gcc make pkgconf-pkg-config webkit2gtk4.1-devel

# Arch Linux
sudo pacman -S base-devel pkgconf webkit2gtk-4.1
```

---

## Quick Start

1. **Clone the repository into your project directory:**

   ```sh
   git clone git@github.com:NOOUBY-DEV/jenview.git my-app
   cd my-app
   ```

2. **Initialize your workspace:**

   ```sh
   make init
   ```

   This removes repository-only files (`testing/`, `compile_flags.txt`, `LICENSE`, `README.md`, `.git/`, `.gitignore`) and creates `source/ui/` with a starter `source/main.c`.

3. **Build and run:**

   ```sh
   make build-run
   ```

---

## Makefile Targets

| Command | Description |
| :--- | :--- |
| `make init` | Removes template/repo files and creates `source/main.c` + `source/ui/` |
| `make build` | Recursively compiles all `.c` files in `source/` with jenview into `build/app` |
| `make run` | Runs the compiled binary (`build/app`) |
| `make build-run` | Builds and runs the application |
| `make test` | Builds and runs the built-in test suites (available before `make init`) |
| `make clean` | Removes the `build/` directory |

You can override the output name, compiler, or compiler flags on the command line:

```sh
make build-run APP_NAME=my-app CC=clang UI_DIR=source/ui
```

---

## Minimal Example

Include the public header relative to `source/`:

```c
#include "../jenview/include/jenview.h"
```

### `source/main.c`

```c
#include "../jenview/include/jenview.h"

#include <stdio.h>

static void on_greet(const char *arg, void *user_data)
{
        (void)user_data;

        char reply[128];
        snprintf(reply, sizeof(reply), "Hello, %s!", (arg && arg[0]) ? arg : "World");
        jenview_call("show_reply", reply);
}

static void on_quit(const char *arg, void *user_data)
{
        (void)arg;
        (void)user_data;

        jenview_stop();
}

int main(void)
{
        if (!jenview_init("My App", 800, 600))
        {
                return 1;
        }

        jenview_bindfile("source/ui/index.html", "/", NULL);
        jenview_bindcallback("greet", on_greet, NULL);
        jenview_bindcallback("quit", on_quit, NULL);

        jenview_run();
        jenview_destroy();

        return 0;
}
```

### `source/ui/index.html`

```html
<!doctype html>
<html>
<head>
        <meta charset="utf-8">
        <title>My App</title>
</head>
<body>
        <h1 id="output">Waiting for C...</h1>
        <input id="name" type="text" value="World">
        <button id="greet-btn" type="button">Greet</button>
        <button id="quit-btn" type="button">Quit</button>

        <script>
                window.show_reply = function(message) {
                        document.getElementById("output").textContent = message;
                };

                document.getElementById("greet-btn").addEventListener("click", function() {
                        const name = document.getElementById("name").value;
                        window.jenview_call("greet", name);
                });

                document.getElementById("quit-btn").addEventListener("click", function() {
                        window.jenview_call("quit");
                });
        </script>
</body>
</html>
```

---

## Baking Assets Into the Binary

To ship a single standalone executable with no external UI files on disk, place your web files under `source/ui/` (configurable via `UI_DIR=...`).

During `make build`, jenview's pure-C11 asset baker (`jenview/source/baker.c`) automatically converts every file in `source/ui/` into C byte arrays in `build/generated/jenview_assets.h`, which `jenview.h` includes automatically via a file-relative path — no extra `#include` or compiler `-I` flags needed (so your LSP picks up all symbols out of the box):

- `source/ui/index.html` → symbol `index_html`
- `source/ui/css/base.css` → symbol `css_base_css`
- `source/ui/js/app.js` → symbol `js_app_js`

*(Slashes, dots, dashes, and spaces become `_`.)*

### Example

```c
#include "../jenview/include/jenview.h"

#include <stdio.h>

int main(void)
{
        if (!jenview_init("Standalone App", 800, 600))
        {
                return 1;
        }

        JENVIEW_BIND_ASSET(index_html, "/", "text/html");
        JENVIEW_BIND_ASSET(css_base_css, "/css/base.css", NULL);
        JENVIEW_BIND_ASSET(js_app_js, "/js/app.js", NULL);

        // Text assets are also NUL-terminated for direct const char * access:
        const char *html = JENVIEW_ASSET_STR(index_html);
        size_t html_len  = JENVIEW_ASSET_SIZE(index_html);
        printf("Baked index.html (%zu bytes)\n", html_len);
        (void)html;

        jenview_run();
        jenview_destroy();
        return 0;
}
```

### Generated Macros

| Macro | Expands To |
| :--- | :--- |
| `JENVIEW_BIND_ASSET(name, route, mime)` | Calls `jenview_bindmem(...)` for the baked asset |
| `JENVIEW_SET_ICON_ASSET(name)` | Calls `jenview_set_icon_mem(...)` using the baked asset |
| `JENVIEW_ASSET_DATA(name)` | `const unsigned char *` pointer to the raw bytes |
| `JENVIEW_ASSET_SIZE(name)` | Exact `size_t` byte length (excluding trailing NUL) |
| `JENVIEW_ASSET_STR(name)` | NUL-terminated `const char *` view of the baked asset |

The resulting `build/app` binary can be copied anywhere (e.g. `~/Documents`) and run with zero external files.

---

## C API Reference

### Summary

| Function | Purpose |
| :--- | :--- |
| `jenview_init(title, width, height)` | Initialize global state and create the native window and webview |
| `jenview_last_error()` | Get the thread-local error message from the last failed call (or `""`) |
| `jenview_bindfile(file_path, route, mime_type)` | Load a local file into memory and bind it to an `app://localhost` route |
| `jenview_bindmem(data, size, route, mime_type)` | Copy an in-memory buffer and bind it to an `app://localhost` route |
| `jenview_bindcallback(name, fn, user_data)` | Register a one-way C callback callable from JavaScript |
| `jenview_bindinvoke(name, fn, user_data)` | Register a Promise-based request/response C handler |
| `jenview_resolve(req_id, result)` | Resolve a pending `window.jenview_invoke` Promise |
| `jenview_reject(req_id, error)` | Reject a pending `window.jenview_invoke` Promise |
| `jenview_navigate(url)` | Navigate the webview to a specific URL |
| `jenview_set_title(title)` | Update the window title |
| `jenview_set_size(width, height)` | Resize the window |
| `jenview_set_min_size(width, height)` | Set minimum window size (`<= 0` clears the constraint) |
| `jenview_set_max_size(width, height)` | Set maximum window size (`<= 0` clears the constraint) |
| `jenview_set_resizable(resizable)` | Allow or lock window resizing |
| `jenview_set_fullscreen(fullscreen)` | Enter or exit fullscreen mode |
| `jenview_set_maximized(maximized)` | Maximize or unmaximize the window |
| `jenview_minimize()` | Minimize (iconify) the window |
| `jenview_set_icon_file(file_path)` | Set the window icon from an image file on disk |
| `jenview_set_icon_mem(data, size)` | Set the window icon from an in-memory image buffer |
| `jenview_set_devtools(enabled)` | Enable or disable the Web Inspector / DevTools |
| `jenview_set_external_links(enabled)` | Open clicked `http://`/`https://`/`mailto:` links in the default system browser |
| `jenview_open_url(url)` | Open an `http://`, `https://`, or `mailto:` URL in the default system browser |
| `jenview_dialog_open_file(title, filter, out_path, out_size)` | Show a native open-file dialog |
| `jenview_dialog_save_file(title, default_name, filter, out_path, out_size)` | Show a native save-file dialog |
| `jenview_dialog_pick_folder(title, out_path, out_size)` | Show a native folder-picker dialog |
| `jenview_on_ready(fn, user_data)` | Register a callback invoked when page load finishes |
| `jenview_on_close(fn, user_data)` | Intercept window close requests (return `false` to cancel) |
| `jenview_run()` | Show the window and run the native event loop (blocking) |
| `jenview_dispatch(fn, user_data)` | Schedule a callback to run safely on the main UI thread (thread-safe) |
| `jenview_call(fn_name, arg)` | Call `window[fn_name](arg)` in JavaScript with automatic escaping |
| `jenview_eval(script)` | Execute raw JavaScript code in the webview |
| `jenview_stop()` | Exit the event loop cleanly |
| `jenview_destroy()` | Close the window and free all internal resources |

### Lifecycle

```c
typedef void (*jenview_dispatch_fn)(void *user_data);
typedef void (*jenview_ready_fn)(void *user_data);
typedef bool (*jenview_close_fn)(void *user_data);

bool jenview_init(const char *title, int width, int height);
void jenview_run(void);
void jenview_stop(void);
bool jenview_dispatch(jenview_dispatch_fn fn, void *user_data);
void jenview_on_ready(jenview_ready_fn fn, void *user_data);
void jenview_on_close(jenview_close_fn fn, void *user_data);
void jenview_destroy(void);
const char *jenview_last_error(void);
```

- **`jenview_init`** creates the native window and webview. `title` defaults to `"jenview"` if `NULL` or empty; `width` and `height` must be greater than `0`. Returns `false` on invalid arguments, double initialization, or OS initialization failure.
- **`jenview_run`** shows the window and blocks until the window is closed or `jenview_stop` is called. If `jenview_navigate` has not been called beforehand, it automatically loads `app://localhost/` (or the first bound route if `"/"` is not bound).
- **`jenview_stop`** exits the running event loop cleanly (typically invoked from inside a C callback or dispatched function).
- **`jenview_dispatch`** safely schedules `fn(user_data)` to execute asynchronously on the main UI thread. All other UI and webview functions (`jenview_call`, `jenview_eval`, `jenview_set_title`, `jenview_set_size`, `jenview_set_devtools`, `jenview_navigate`, `jenview_stop`) must be called on the main thread; call `jenview_dispatch` from worker threads to marshal UI work back onto it. Returns `false` if `fn` is `NULL`, jenview is not initialized, the window has already closed, or allocation fails (in which case `fn` will not run). Stop/join worker threads before calling `jenview_destroy`.
- **`jenview_on_ready`** registers a callback invoked whenever a top-level page finishes loading — ideal for pushing initial state via `jenview_call` once the DOM and scripts are ready. Pass `NULL` to clear.
- **`jenview_on_close`** registers a callback invoked when the user tries to close the window. Return `true` to allow closing or `false` to cancel (e.g. to prompt about unsaved work). Pass `NULL` to clear.
- **`jenview_destroy`** tears down the window and frees all bound assets and callbacks. Any queued dispatch tasks that have not yet run are discarded without executing. Always call this after `jenview_run` returns.
- **`jenview_last_error`** returns a thread-local, NUL-terminated description of the most recent failed `bool`-returning `jenview_*` call, or `""` (never `NULL`) if the last call succeeded.

### Assets

```c
bool jenview_bindfile(const char *file_path, const char *route, const char *mime_type);
bool jenview_bindmem(const void *data, size_t size, const char *route, const char *mime_type);
```

Bind static or embedded assets (up to 64 MiB each) to `app://localhost<route>`:

- **`jenview_bindfile`** reads a file from disk into memory.
- **`jenview_bindmem`** copies `size` bytes from `data` into internal memory, letting you embed UI files directly inside your C binary (e.g. via `xxd -i` or C23 `#embed`) so the executable does not depend on external files on disk.
- **`route`** — URL path (e.g. `"/"`, `"/style.css"`, `"/js/app.js"`). A leading `/` is prepended automatically if omitted. Binding an existing route replaces its contents. Percent-encoded URL paths (such as `%20` for spaces) are matched automatically.
- **`mime_type`** — Optional MIME override. Pass `NULL` to auto-detect from the extension of `file_path` (for `jenview_bindfile`) or `route` (for `jenview_bindmem`). Supported extensions: `.html`, `.htm`, `.css`, `.js`, `.mjs`, `.json`, `.svg`, `.png`, `.jpg`, `.jpeg`, `.gif`, `.webp`, `.ico`, `.wasm`, `.woff`, `.woff2`, `.ttf`, `.xml`, `.txt` (falls back to `application/octet-stream`; pass `"text/html"` explicitly when using `jenview_bindmem` on `"/"`).
- Returns `true` on success, `false` if the file cannot be read, size exceeds 64 MiB, or arguments are invalid.

### JS / C Bridge

```c
typedef void (*jenview_callback_fn)(const char *arg, void *user_data);
typedef void (*jenview_invoke_fn)(const char *req_id, const char *arg, void *user_data);

bool jenview_bindcallback(const char *name, jenview_callback_fn fn, void *user_data);
bool jenview_bindinvoke(const char *name, jenview_invoke_fn fn, void *user_data);
void jenview_resolve(const char *req_id, const char *result);
void jenview_reject(const char *req_id, const char *error);
void jenview_call(const char *fn_name, const char *arg);
void jenview_eval(const char *script);
```

- **`jenview_bindcallback`** registers a one-way C function under `name` (invoked by `window.jenview_call`). The name cannot be empty or contain `\n` or `\r`. Re-binding an existing name replaces its callback and `user_data`.
- **`jenview_bindinvoke`** registers a request/response C handler under `name` (invoked by `await window.jenview_invoke(...)`). The handler receives a `req_id` and completes the JavaScript `Promise` by calling **`jenview_resolve(req_id, result)`** or **`jenview_reject(req_id, error)`** — either immediately inside the handler or later on the main thread via `jenview_dispatch` (copy `req_id` if handing off to a worker thread).
- **`jenview_call`** invokes `window[fn_name](arg)` in JavaScript. Both `fn_name` and `arg` are safely escaped; passing `NULL` for `arg` sends an empty string `""`.
- **`jenview_eval`** executes arbitrary raw JavaScript directly inside the webview.

### Window & Navigation

```c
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
```

- **`jenview_navigate`** loads a URL (such as `app://localhost/page.html`, `https://...`, or `data:text/html,...`).
- **`jenview_set_title`** changes the window title (ignored if `NULL` or empty).
- **`jenview_set_size`** resizes the window (`width` and `height` must be greater than `0`).
- **`jenview_set_min_size`** / **`jenview_set_max_size`** set minimum and maximum window bounds in pixels; passing `0` (or `<= 0`) clears that constraint without affecting the other.
- **`jenview_set_resizable`** enables or disables user window resizing.
- **`jenview_set_fullscreen`** / **`jenview_set_maximized`** / **`jenview_minimize`** toggle fullscreen, toggle maximized state, or minimize the window.
- **`jenview_set_icon_file`** / **`jenview_set_icon_mem`** set the window icon from PNG, SVG, ICO, JPEG, or WebP data (up to 16 MiB). For baked assets, use `JENVIEW_SET_ICON_ASSET(name)`.
- **`jenview_set_devtools`** enables or disables the built-in Web Inspector / DevTools (disabled by default). When enabled, right-clicking the page exposes "Inspect Element"; setting `false` also closes an open inspector.
- **`jenview_set_external_links`** intercepts clicked `http://`, `https://`, and `mailto:` links (including `target="_blank"` and `window.open`) and opens them in the user's default system browser instead of navigating the app window away. Internal `app://localhost` links and explicit `jenview_navigate` calls still load inside the webview.
- **`jenview_open_url`** opens an `http://`, `https://`, or `mailto:` URL in the user's default browser (rejects unsafe schemes such as `file://` or `javascript:`). On Linux, uses `gtk_show_uri_on_window` (XDG Desktop Portal / `mimeapps.list`), falling back to `xdg-open` and then `$BROWSER` without invoking a shell.

These functions can be called either before `jenview_run` or at runtime from inside a C callback.

### Native File Dialogs

```c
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
```

- Writes the selected path into the caller-provided buffer `out_path` and returns `true`; returns `false` (leaving `out_path` empty) if the user cancels, arguments are invalid, or the path does not fit in `out_size`.
- **`title`** — Optional dialog title (`NULL` uses a sensible default).
- **`default_name`** — Optional suggested filename for save dialogs (e.g. `"notes.txt"`).
- **`filter`** — Optional glob filter, either bare (`"*.png;*.jpg;*.svg"`) or labeled (`"Images|*.png;*.jpg;*.svg"`). An `"All Files"` fallback filter is also added automatically.
- **Linux desktop integration** — Uses `GtkFileChooserNative` with automatic **XDG Desktop Portal** detection when `org.freedesktop.portal.Desktop` is active on the session bus (so KDE, GNOME, and Wayland/WM setups using `xdg-desktop-portal-kde`, `xdg-desktop-portal-gtk`, or `xdg-desktop-portal-termfilechooser` like yazi/ranger/lf use the user's configured picker), falling back cleanly to GTK3's built-in dialog when no portal is running (or when `GTK_USE_PORTAL=0` is set).

---

## Frontend Integration (HTML, CSS, JS)

jenview renders standard HTML, CSS, and JavaScript inside the native system webview. Only a few jenview-specific conventions apply:

### Referencing Bound Assets

All files bound with `jenview_bindfile` are served from the `app://localhost` origin. Reference them with root-relative paths in your HTML, CSS, and JS:

```html
<link rel="stylesheet" href="/style.css">
<img src="/logo.svg" alt="Logo">
<script type="module" src="/js/main.js"></script>
```

- Every file requested by the page must be bound with `jenview_bindfile`; unbound routes return a `404` error.
- The `app://` scheme is registered as secure and CORS-enabled, so ES modules (`<script type="module">`) and `fetch("/data.json")` work out of the box.
- Query strings and fragments (e.g. `/data.json?v=1`) are stripped, and percent-encoded characters (e.g. `%20`) are decoded when matching bound routes.

### Calling C from JavaScript

jenview automatically injects `window.jenview_call` and `window.jenview_invoke` before any page script executes:

```js
// One-way fire-and-forget call (bound with jenview_bindcallback)
window.jenview_call("callback_name", "optional string argument");

// Async request/response call returning a Promise<string> (bound with jenview_bindinvoke)
try {
        const reply = await window.jenview_invoke("read_config", "theme");
        console.log(reply);
} catch (err) {
        console.error(err.message);
}
```

- The second argument is optional and is always converted to a string (`""` if omitted, `null`, or `undefined`).
- `window.jenview_call` is one-way (no return value); calling an unbound name is safely ignored.
- `window.jenview_invoke` resolves with the string passed to `jenview_resolve` or rejects with an `Error` containing the message passed to `jenview_reject` (or rejects automatically if the handler name is unknown).

### Receiving Calls from C

`jenview_call("fn_name", arg)` looks up `window["fn_name"]` and invokes it only if it is a function.

- Always attach receiver functions explicitly to `window`:

  ```js
  window.on_update = function(payload) {
          const data = JSON.parse(payload);
          // update UI
  };
  ```

- This is especially important inside `<script type="module">` or when using `const`/`let`, where top-level declarations are not added to `window`.
- Arguments passed between C and JS are always strings. Use `JSON.stringify` / `JSON.parse` when exchanging structured objects.

---

## License

This project is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE) for details.
