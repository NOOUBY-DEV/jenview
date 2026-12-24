# **jenview**

![C](https://img.shields.io/badge/C-11-blue.svg)

A minimal webview library for pure-C developers.

jenview lets you build desktop apps using C for the backend and standard HTML, CSS, and JavaScript for the UI. It is designed to be cloned and built directly inside your project with a minimalist C API and no extra framework overhead.

<br>

## **AI Disclaimer**

> This project is fully written in AI, if you don't like it, then don't use it and do not complain. But to those who are skeptical, AI is not a slop faucet, it is a tool to build useful things (eg. boilerplate code), and it can be done well with the right engineering mindset and awareness.

<br>

## **Table of Contents**

* [Platform Support](#platform-support)
* [Installation and Setup](#installation-and-setup)
* [API Documentation](#api-documentation)
* [Minimal Example](#minimal-example)

<br>
<br>

## **Platform Support**

Linux is supported only for now (GTK3 + WebKitGTK 4.1). macOS and Windows backends are planned next.

<br>
<br>

## **Installation and Setup**

jenview uses a direct clone-and-build-within workflow.

### Quick Start

1. Clone the repository:

```sh
git clone git@github.com:NOOUBY-DEV/jenview.git my-app
cd my-app
```

2. Initialize your workspace:

```sh
make init
```

`make init` removes `testing/`, `compile-flags.txt`, `.git/`, and `.gitignore`, then creates a `source/` directory with a starter `source/main.c`.

3. Build and run your app:

```sh
make build-run
```

### Makefile Commands

* `make init` — cleans repo-only files and sets up `source/`
* `make build` — compiles all `.c` files in `source/` (recursively) with jenview into `build/app`
* `make run` — runs `build/app`
* `make build-run` — builds and runs `build/app`
* `make test` — builds and runs the built-in test suites (only available before `make init`)
* `make clean` — removes the `build/` directory

You can override the output binary name or compiler if needed:

```sh
make build-run APP_NAME=my-app CC=clang
```

<br>
<br>

## **API Documentation**

Include the public header using a relative path from `source/`:

```c
#include "../jenview/include/jenview.h"
```

The functions below are ordered by how you use them in a typical application.

### 1. Initialize

```c
bool jenview_init(const char *title, int width, int height);
```

Initializes the global jenview instance and creates the native window and webview.

* `title`: window title (defaults to `"jenview"` if `NULL` or empty)
* `width`, `height`: initial window size in pixels (must be greater than `0`)
* Returns `true` on success, `false` on failure.

### 2. Bind Assets

```c
bool jenview_bindfile(const char *file_path, const char *route, const char *mime_type);
```

Loads a local file into memory and binds it to an internal `app://localhost` route.

* `file_path`: path to the file on disk
* `route`: URL route (e.g. `"/"`, `"/style.css"`, `"/js/app.js"`). Leading `/` is added automatically if omitted.
* `mime_type`: optional MIME type override. Pass `NULL` to auto-detect from the file extension (`.html`, `.css`, `.js`, `.mjs`, `.json`, `.svg`, `.png`, `.jpg`, `.gif`, `.webp`, `.ico`, `.wasm`, `.woff`, `.woff2`, `.ttf`, `.xml`, `.txt`).
* Returns `true` on success, `false` if the file cannot be read or arguments are invalid.

If you do not call `jenview_navigate`, `jenview_run` automatically loads `"/"` (or the first bound route if `"/"` is not bound).

### 3. Bind Callbacks (JS to C)

```c
typedef void (*jenview_callback_fn)(const char *arg, void *user_data);

bool jenview_bindcallback(const char *name, jenview_callback_fn fn, void *user_data);
```

Registers a C function that JavaScript can call by name.

* `name`: callback name (cannot be empty or contain `\n` / `\r`)
* `fn`: C callback function
* `user_data`: optional pointer passed to `fn` on each call
* Returns `true` on success, `false` on invalid arguments.

From JavaScript, call the bound C function with:

```js
window.jenview_call("callback_name", "optional string argument");
```

### 4. Window Controls and Navigation (Optional)

```c
void jenview_navigate(const char *url);
void jenview_set_title(const char *title);
void jenview_set_size(int width, int height);
```

* `jenview_navigate`: loads a custom URL (e.g. `app://localhost/page.html`, `https://...`, or `data:text/html,...`).
* `jenview_set_title`: updates the window title.
* `jenview_set_size`: resizes the window (width and height must be greater than `0`).

These can be called before `jenview_run` or at runtime from inside a C callback.

### 5. Run the Event Loop

```c
void jenview_run(void);
```

Shows the window and enters the native event loop. This blocks until the user closes the window or `jenview_stop` is called.

### 6. Call JavaScript from C (Runtime)

```c
void jenview_call(const char *fn_name, const char *arg);
void jenview_eval(const char *script);
```

* `jenview_call`: invokes `window[fn_name](arg)` in JavaScript. Both `fn_name` and `arg` are safely escaped.
* `jenview_eval`: executes raw JavaScript code directly in the webview.

### 7. Stop the Event Loop

```c
void jenview_stop(void);
```

Exits the event loop cleanly. Typically called from a C callback triggered by the UI (e.g. a quit button).

### 8. Destroy and Clean Up

```c
void jenview_destroy(void);
```

Closes the window if still open and frees all internal resources, bound assets, and callbacks. Always call this after `jenview_run` returns.

<br>
<br>

## **Minimal Example**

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

int main(void)
{
        if (!jenview_init("My App", 800, 600))
        {
                return 1;
        }

        jenview_bindfile("source/ui/index.html", "/", NULL);
        jenview_bindcallback("greet", on_greet, NULL);

        jenview_run();
        jenview_destroy();

        return 0;
}
```
