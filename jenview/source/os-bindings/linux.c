#if defined(__linux__)

#include "os-bindings.h"
#include "../syswrap.h"

#include <gtk/gtk.h>
#include <webkit2/webkit2.h>




static const char *BRIDGE_HANDLER_NAME = "jenview";
static const char *BRIDGE_SIGNAL_NAME = "script-message-received::jenview";
static const char *BRIDGE_INIT_SCRIPT =
        "(function() {"
        "    var next_id = 1;"
        "    var pending = Object.create(null);"
        "    window.jenview_send = function(msg) {"
        "        window.webkit.messageHandlers.jenview.postMessage(String(msg));"
        "    };"
        "    window.jenview_call = function(name, arg) {"
        "        var payload = (arg === undefined || arg === null) ? '' : String(arg);"
        "        window.jenview_send(String(name) + '\\n' + payload);"
        "    };"
        "    window.jenview_invoke = function(name, arg) {"
        "        var fn_name = (name === undefined || name === null) ? '' : String(name);"
        "        if (!fn_name || fn_name.indexOf('\\n') !== -1 || fn_name.indexOf('\\r') !== -1) {"
        "            return Promise.reject(new Error('Invalid invoke handler name'));"
        "        }"
        "        var payload = (arg === undefined || arg === null) ? '' : String(arg);"
        "        var id = String(next_id++);"
        "        return new Promise(function(resolve, reject) {"
        "            pending[id] = { resolve: resolve, reject: reject };"
        "            window.jenview_send('\\r' + id + '\\n' + fn_name + '\\n' + payload);"
        "        });"
        "    };"
        "    window.__jenview_reply = function(id, ok, payload) {"
        "        var entry = pending[id];"
        "        if (!entry) return;"
        "        delete pending[id];"
        "        if (ok) {"
        "            entry.resolve(payload);"
        "        } else {"
        "            entry.reject(new Error(payload));"
        "        }"
        "    };"
        "})();";




typedef struct jenview_dispatch_gate
{
        GMutex lock;
        int refcount;
        bool alive;
} jenview_dispatch_gate;


typedef struct jenview_dispatch_task
{
        jenview_dispatch_gate *gate;
        jenview_os_dispatch_fn fn;
        void *user_data;
} jenview_dispatch_task;


struct jenview_os_state
{
        GtkWidget *window;
        GtkWidget *webview;
        WebKitWebContext *context;
        WebKitUserContentManager *content_manager;
        jenview_dispatch_gate *dispatch_gate;
        jenview_os_asset_fn asset_cb;
        jenview_os_message_fn message_cb;
        jenview_os_ready_fn ready_cb;
        jenview_os_close_fn close_cb;
        void *user_data;
        int min_width;
        int min_height;
        int max_width;
        int max_height;
        bool external_links;
        bool is_running;
};




static void apply_size_hints(jenview_os_state *os)
{
        if (!os || !os->window)
        {
                return;
        }

        GdkGeometry hints = { 0 };
        GdkWindowHints mask = 0;

        bool has_min = (os->min_width > 0 && os->min_height > 0);
        bool has_max = (os->max_width > 0 && os->max_height > 0);

        if (has_min)
        {
                hints.min_width = os->min_width;
                hints.min_height = os->min_height;
                mask |= GDK_HINT_MIN_SIZE;
        }

        if (has_max)
        {
                hints.max_width = (has_min && os->max_width < os->min_width)
                        ? os->min_width
                        : os->max_width;
                hints.max_height = (has_min && os->max_height < os->min_height)
                        ? os->min_height
                        : os->max_height;
                mask |= GDK_HINT_MAX_SIZE;
        }

        gtk_window_set_geometry_hints(GTK_WINDOW(os->window), NULL, &hints, mask);
}




static void dispatch_gate_close(jenview_dispatch_gate *gate)
{
        if (!gate)
        {
                return;
        }

        g_mutex_lock(&gate->lock);
        gate->alive = false;
        g_mutex_unlock(&gate->lock);
}


static void dispatch_gate_unref(jenview_dispatch_gate *gate)
{
        if (!gate)
        {
                return;
        }

        bool should_free = false;

        g_mutex_lock(&gate->lock);
        gate->refcount--;
        should_free = (gate->refcount == 0);
        g_mutex_unlock(&gate->lock);

        if (should_free)
        {
                g_mutex_clear(&gate->lock);
                jenview_sys_free(gate);
        }
}


static gboolean on_dispatch_idle(gpointer user_data)
{
        jenview_dispatch_task *task = (jenview_dispatch_task *)user_data;
        bool should_run = false;

        g_mutex_lock(&task->gate->lock);
        should_run = task->gate->alive;
        g_mutex_unlock(&task->gate->lock);

        if (should_run && task->fn)
        {
                task->fn(task->user_data);
        }

        return G_SOURCE_REMOVE;
}


static void on_dispatch_destroy(gpointer user_data)
{
        jenview_dispatch_task *task = (jenview_dispatch_task *)user_data;

        dispatch_gate_unref(task->gate);
        jenview_sys_free(task);
}


static gboolean on_window_delete(GtkWidget *widget, GdkEvent *event, gpointer user_data)
{
        (void)widget;
        (void)event;
        jenview_os_state *os = (jenview_os_state *)user_data;

        if (os->close_cb)
        {
                bool allow_close = os->close_cb(os->user_data);
                return allow_close ? FALSE : TRUE;
        }

        return FALSE;
}


static bool uri_has_external_scheme(const char *uri)
{
        if (!uri)
        {
                return false;
        }

        static const char *SCHEMES[] = { "http://", "https://", "mailto:" };

        for (size_t i = 0; i < sizeof(SCHEMES) / sizeof(SCHEMES[0]); i++)
        {
                const char *s = uri;
                const char *p = SCHEMES[i];

                while (*p != '\0' && *s != '\0' &&
                        jenview_sys_tolower(*s) == jenview_sys_tolower(*p))
                {
                        s++;
                        p++;
                }

                if (*p == '\0')
                {
                        return true;
                }
        }

        return false;
}


static gboolean on_decide_policy(
        WebKitWebView *webview,
        WebKitPolicyDecision *decision,
        WebKitPolicyDecisionType type,
        gpointer user_data
)
{
        (void)webview;
        jenview_os_state *os = (jenview_os_state *)user_data;

        if (!os || !os->external_links)
        {
                return FALSE;
        }

        if (type != WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION &&
                type != WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION)
        {
                return FALSE;
        }

        WebKitNavigationPolicyDecision *nav_decision = WEBKIT_NAVIGATION_POLICY_DECISION(decision);
        WebKitNavigationAction *action = webkit_navigation_policy_decision_get_navigation_action(nav_decision);
        if (!action)
        {
                return FALSE;
        }

        if (type == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION &&
                webkit_navigation_action_get_navigation_type(action) != WEBKIT_NAVIGATION_TYPE_LINK_CLICKED)
        {
                return FALSE;
        }

        WebKitURIRequest *request = webkit_navigation_action_get_request(action);
        const char *uri = request ? webkit_uri_request_get_uri(request) : NULL;

        if (uri && uri_has_external_scheme(uri))
        {
                webkit_policy_decision_ignore(decision);
                jenview_os_open_url(os, uri);
                return TRUE;
        }

        return FALSE;
}


static void on_load_changed(WebKitWebView *webview, WebKitLoadEvent event, gpointer user_data)
{
        (void)webview;
        jenview_os_state *os = (jenview_os_state *)user_data;

        if (event == WEBKIT_LOAD_FINISHED && os->ready_cb)
        {
                os->ready_cb(os->user_data);
        }
}


static void on_window_destroy(GtkWidget *widget, gpointer user_data)
{
        (void)widget;
        jenview_os_state *os = (jenview_os_state *)user_data;

        dispatch_gate_close(os->dispatch_gate);

        os->window = NULL;
        os->webview = NULL;

        if (os->is_running)
        {
                os->is_running = false;
                gtk_main_quit();
        }
}


static void on_uri_scheme_request(WebKitURISchemeRequest *request, gpointer user_data)
{
        static const char *ERROR_DOMAIN = "jenview";
        static const int ERROR_NOT_FOUND = 404;

        jenview_os_state *os = (jenview_os_state *)user_data;
        const char *uri = webkit_uri_scheme_request_get_uri(request);
        jenview_os_asset asset = { 0 };

        if (os->asset_cb && os->asset_cb(uri, &asset, os->user_data))
        {
                gpointer data_copy = asset.size > 0
                        ? g_memdup2(asset.data, asset.size)
                        : NULL;

                GInputStream *stream = g_memory_input_stream_new_from_data(
                        data_copy,
                        (gssize)asset.size,
                        data_copy ? g_free : NULL
                );

                webkit_uri_scheme_request_finish(
                        request,
                        stream,
                        (gint64)asset.size,
                        asset.mime_type
                );

                g_object_unref(stream);
                return;
        }

        GError *error = g_error_new(
                g_quark_from_static_string(ERROR_DOMAIN),
                ERROR_NOT_FOUND,
                "Asset not found: %s",
                uri
        );

        webkit_uri_scheme_request_finish_error(request, error);
        g_error_free(error);
}


static void on_script_message(
        WebKitUserContentManager *manager,
        WebKitJavascriptResult *result,
        gpointer user_data
)
{
        (void)manager;
        jenview_os_state *os = (jenview_os_state *)user_data;

        if (!os->message_cb)
        {
                return;
        }

        JSCValue *value = webkit_javascript_result_get_js_value(result);

        if (jsc_value_is_string(value))
        {
                char *message = jsc_value_to_string(value);
                if (message)
                {
                        os->message_cb(message, os->user_data);
                        g_free(message);
                }
        }
}




jenview_os_state *jenview_os_create(const jenview_os_config *config)
{
        if (!config)
        {
                return NULL;
        }

        if (!gtk_init_check(NULL, NULL))
        {
                jenview_sys_set_error("failed to initialize GTK display");
                return NULL;
        }

        jenview_os_state *os = jenview_sys_calloc(1, sizeof(jenview_os_state));
        if (!os)
        {
                jenview_sys_set_error("out of memory");
                return NULL;
        }

        os->asset_cb = config->asset_cb;
        os->message_cb = config->message_cb;
        os->ready_cb = config->ready_cb;
        os->close_cb = config->close_cb;
        os->user_data = config->user_data;


        os->context = webkit_web_context_new();
        if (!os->context)
        {
                jenview_sys_set_error("failed to create WebKit web context");
                jenview_sys_free(os);
                return NULL;
        }

        if (config->uri_scheme && config->asset_cb)
        {
                webkit_web_context_register_uri_scheme(
                        os->context,
                        config->uri_scheme,
                        on_uri_scheme_request,
                        os,
                        NULL
                );

                WebKitSecurityManager *security = webkit_web_context_get_security_manager(os->context);
                webkit_security_manager_register_uri_scheme_as_secure(security, config->uri_scheme);
                webkit_security_manager_register_uri_scheme_as_cors_enabled(security, config->uri_scheme);
        }


        os->content_manager = webkit_user_content_manager_new();
        if (!os->content_manager)
        {
                g_object_unref(os->context);
                jenview_sys_free(os);
                return NULL;
        }

        os->dispatch_gate = jenview_sys_calloc(1, sizeof(jenview_dispatch_gate));
        if (!os->dispatch_gate)
        {
                g_object_unref(os->content_manager);
                g_object_unref(os->context);
                jenview_sys_free(os);
                return NULL;
        }

        g_mutex_init(&os->dispatch_gate->lock);
        os->dispatch_gate->refcount = 1;
        os->dispatch_gate->alive = true;

        webkit_user_content_manager_register_script_message_handler(
                os->content_manager,
                BRIDGE_HANDLER_NAME
        );

        g_signal_connect(
                os->content_manager,
                BRIDGE_SIGNAL_NAME,
                G_CALLBACK(on_script_message),
                os
        );

        WebKitUserScript *init_script = webkit_user_script_new(
                BRIDGE_INIT_SCRIPT,
                WEBKIT_USER_CONTENT_INJECT_ALL_FRAMES,
                WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START,
                NULL,
                NULL
        );

        webkit_user_content_manager_add_script(os->content_manager, init_script);
        webkit_user_script_unref(init_script);


        os->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(os->window), config->title ? config->title : "jenview");
        gtk_window_set_default_size(GTK_WINDOW(os->window), config->width, config->height);

        g_signal_connect(
                os->window,
                "delete-event",
                G_CALLBACK(on_window_delete),
                os
        );

        g_signal_connect(
                os->window,
                "destroy",
                G_CALLBACK(on_window_destroy),
                os
        );

        os->webview = GTK_WIDGET(g_object_new(
                WEBKIT_TYPE_WEB_VIEW,
                "web-context", os->context,
                "user-content-manager", os->content_manager,
                NULL
        ));

        g_signal_connect(
                os->webview,
                "load-changed",
                G_CALLBACK(on_load_changed),
                os
        );

        g_signal_connect(
                os->webview,
                "decide-policy",
                G_CALLBACK(on_decide_policy),
                os
        );

        gtk_container_add(GTK_CONTAINER(os->window), os->webview);

        return os;
}


void jenview_os_destroy(jenview_os_state *os)
{
        if (!os)
        {
                return;
        }

        os->asset_cb = NULL;
        os->message_cb = NULL;
        os->ready_cb = NULL;
        os->close_cb = NULL;
        dispatch_gate_close(os->dispatch_gate);

        if (os->is_running)
        {
                os->is_running = false;
                gtk_main_quit();
        }

        if (os->content_manager)
        {
                g_signal_handlers_disconnect_by_data(os->content_manager, os);
                webkit_user_content_manager_unregister_script_message_handler(
                        os->content_manager,
                        BRIDGE_HANDLER_NAME
                );
                g_object_unref(os->content_manager);
                os->content_manager = NULL;
        }

        if (os->webview)
        {
                g_signal_handlers_disconnect_by_data(os->webview, os);
        }

        if (os->window)
        {
                g_signal_handlers_disconnect_by_data(os->window, os);
                gtk_widget_destroy(os->window);
                os->window = NULL;
                os->webview = NULL;
        }

        while (gtk_events_pending())
        {
                gtk_main_iteration();
        }

        if (os->dispatch_gate)
        {
                dispatch_gate_unref(os->dispatch_gate);
                os->dispatch_gate = NULL;
        }

        if (os->context)
        {
                g_object_unref(os->context);
                os->context = NULL;
        }

        jenview_sys_free(os);
}


void jenview_os_run(jenview_os_state *os)
{
        if (!os || !os->window || os->is_running)
        {
                return;
        }

        gtk_widget_show_all(os->window);
        os->is_running = true;
        gtk_main();
        os->is_running = false;
}


void jenview_os_stop(jenview_os_state *os)
{
        if (!os || !os->is_running)
        {
                return;
        }

        os->is_running = false;
        gtk_main_quit();
}


bool jenview_os_dispatch(jenview_os_state *os, jenview_os_dispatch_fn fn, void *user_data)
{
        if (!os || !os->dispatch_gate || !fn)
        {
                return false;
        }

        jenview_dispatch_gate *gate = os->dispatch_gate;

        jenview_dispatch_task *task = jenview_sys_malloc(sizeof(jenview_dispatch_task));
        if (!task)
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        g_mutex_lock(&gate->lock);
        if (!gate->alive)
        {
                g_mutex_unlock(&gate->lock);
                jenview_sys_free(task);
                jenview_sys_set_error("cannot dispatch after window close");
                return false;
        }

        gate->refcount++;
        g_mutex_unlock(&gate->lock);

        task->gate = gate;
        task->fn = fn;
        task->user_data = user_data;

        g_idle_add_full(
                G_PRIORITY_DEFAULT_IDLE,
                on_dispatch_idle,
                task,
                on_dispatch_destroy
        );

        return true;
}


void jenview_os_navigate(jenview_os_state *os, const char *url)
{
        if (!os || !os->webview || !url)
        {
                return;
        }

        webkit_web_view_load_uri(WEBKIT_WEB_VIEW(os->webview), url);
}


void jenview_os_eval_js(jenview_os_state *os, const char *script)
{
        if (!os || !os->webview || !script)
        {
                return;
        }

        webkit_web_view_evaluate_javascript(
                WEBKIT_WEB_VIEW(os->webview),
                script,
                -1,
                NULL,
                NULL,
                NULL,
                NULL,
                NULL
        );
}


void jenview_os_set_title(jenview_os_state *os, const char *title)
{
        if (!os || !os->window || !title)
        {
                return;
        }

        gtk_window_set_title(GTK_WINDOW(os->window), title);
}


void jenview_os_set_size(jenview_os_state *os, int width, int height)
{
        if (!os || !os->window)
        {
                return;
        }

        gtk_window_set_default_size(GTK_WINDOW(os->window), width, height);
        gtk_window_resize(GTK_WINDOW(os->window), width, height);
}


void jenview_os_set_min_size(jenview_os_state *os, int width, int height)
{
        if (!os || !os->window)
        {
                return;
        }

        if (width > 0 && height > 0)
        {
                os->min_width = width;
                os->min_height = height;
        }
        else
        {
                os->min_width = 0;
                os->min_height = 0;
        }

        apply_size_hints(os);
}


void jenview_os_set_max_size(jenview_os_state *os, int width, int height)
{
        if (!os || !os->window)
        {
                return;
        }

        if (width > 0 && height > 0)
        {
                os->max_width = width;
                os->max_height = height;
        }
        else
        {
                os->max_width = 0;
                os->max_height = 0;
        }

        apply_size_hints(os);
}


void jenview_os_set_resizable(jenview_os_state *os, bool resizable)
{
        if (!os || !os->window)
        {
                return;
        }

        gtk_window_set_resizable(GTK_WINDOW(os->window), resizable ? TRUE : FALSE);
}


void jenview_os_set_fullscreen(jenview_os_state *os, bool fullscreen)
{
        if (!os || !os->window)
        {
                return;
        }

        if (fullscreen)
        {
                gtk_window_fullscreen(GTK_WINDOW(os->window));
        }
        else
        {
                gtk_window_unfullscreen(GTK_WINDOW(os->window));
        }
}


void jenview_os_set_maximized(jenview_os_state *os, bool maximized)
{
        if (!os || !os->window)
        {
                return;
        }

        if (maximized)
        {
                gtk_window_maximize(GTK_WINDOW(os->window));
        }
        else
        {
                gtk_window_unmaximize(GTK_WINDOW(os->window));
        }
}


void jenview_os_minimize(jenview_os_state *os)
{
        if (!os || !os->window)
        {
                return;
        }

        gtk_window_iconify(GTK_WINDOW(os->window));
}


bool jenview_os_set_icon_mem(jenview_os_state *os, const void *data, size_t size)
{
        if (!os || !os->window || !data || size == 0)
        {
                return false;
        }

        GInputStream *stream = g_memory_input_stream_new_from_data(data, (gssize)size, NULL);
        if (!stream)
        {
                return false;
        }

        GError *error = NULL;
        GdkPixbuf *pixbuf = gdk_pixbuf_new_from_stream(stream, NULL, &error);
        g_object_unref(stream);

        if (!pixbuf)
        {
                if (error)
                {
                        jenview_sys_set_error(error->message ? error->message : "failed to decode icon image");
                        g_error_free(error);
                }
                else
                {
                        jenview_sys_set_error("failed to decode icon image");
                }
                return false;
        }

        gtk_window_set_icon(GTK_WINDOW(os->window), pixbuf);
        g_object_unref(pixbuf);
        return true;
}


void jenview_os_set_devtools(jenview_os_state *os, bool enabled)
{
        if (!os || !os->webview)
        {
                return;
        }

        WebKitSettings *settings = webkit_web_view_get_settings(WEBKIT_WEB_VIEW(os->webview));
        if (!settings)
        {
                return;
        }

        if (!enabled)
        {
                WebKitWebInspector *inspector = webkit_web_view_get_inspector(WEBKIT_WEB_VIEW(os->webview));
                if (inspector)
                {
                        webkit_web_inspector_close(inspector);
                }
        }

        webkit_settings_set_enable_developer_extras(settings, enabled ? TRUE : FALSE);
}


void jenview_os_set_external_links(jenview_os_state *os, bool enabled)
{
        if (!os)
        {
                return;
        }

        os->external_links = enabled;
}


static bool spawn_url_launcher(const char *tool, const char *url)
{
        if (!tool || tool[0] == '\0' || !url)
        {
                return false;
        }

        char *argv[] = { (char *)tool, (char *)url, NULL };
        GError *error = NULL;

        gboolean launched = g_spawn_async(
                NULL,
                argv,
                NULL,
                G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL,
                NULL,
                NULL,
                NULL,
                &error
        );

        if (error)
        {
                g_error_free(error);
        }

        return launched ? true : false;
}


bool jenview_os_open_url(jenview_os_state *os, const char *url)
{
        if (!os || !url || !uri_has_external_scheme(url))
        {
                return false;
        }

        GtkWindow *parent = os->window ? GTK_WINDOW(os->window) : NULL;
        GError *error = NULL;

        if (gtk_show_uri_on_window(parent, url, GDK_CURRENT_TIME, &error))
        {
                return true;
        }

        if (error)
        {
                g_error_free(error);
        }

        if (spawn_url_launcher("xdg-open", url))
        {
                return true;
        }

        const char *browser = g_getenv("BROWSER");
        if (browser && browser[0] != '\0')
        {
                if (spawn_url_launcher(browser, url))
                {
                        return true;
                }
        }

        jenview_sys_set_error("failed to open URL with system browser");
        return false;
}


static void maybe_enable_xdg_portal(void)
{
        static bool checked = false;
        if (checked)
        {
                return;
        }
        checked = true;

        if (g_getenv("GTK_USE_PORTAL") != NULL)
        {
                return;
        }

        GError *error = NULL;
        GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
        if (!bus)
        {
                if (error)
                {
                        g_error_free(error);
                }
                return;
        }

        GVariant *res = g_dbus_connection_call_sync(
                bus,
                "org.freedesktop.DBus",
                "/org/freedesktop/DBus",
                "org.freedesktop.DBus",
                "NameHasOwner",
                g_variant_new("(s)", "org.freedesktop.portal.Desktop"),
                G_VARIANT_TYPE("(b)"),
                G_DBUS_CALL_FLAGS_NONE,
                500,
                NULL,
                &error
        );

        if (res)
        {
                gboolean has_owner = FALSE;
                g_variant_get(res, "(b)", &has_owner);
                g_variant_unref(res);

                if (has_owner)
                {
                        g_setenv("GTK_USE_PORTAL", "1", FALSE);
                }
        }
        else if (error)
        {
                g_error_free(error);
        }

        g_object_unref(bus);
}


static void apply_file_filter(GtkFileChooser *chooser, const char *filter)
{
        if (!chooser || !filter || filter[0] == '\0')
        {
                return;
        }

        const char *pipe = jenview_sys_strchr(filter, '|');
        const char *patterns = pipe ? (pipe + 1) : filter;

        GtkFileFilter *ff = gtk_file_filter_new();
        if (pipe && pipe > filter)
        {
                size_t name_len = (size_t)(pipe - filter);
                char *name = jenview_sys_malloc(name_len + 1);
                if (name)
                {
                        jenview_sys_memcpy(name, filter, name_len);
                        name[name_len] = '\0';
                        gtk_file_filter_set_name(ff, name);
                        jenview_sys_free(name);
                }
        }
        else
        {
                gtk_file_filter_set_name(ff, filter);
        }

        bool added_any = false;
        const char *p = patterns;

        while (*p != '\0')
        {
                while (*p == ' ' || *p == ';' || *p == ',')
                {
                        p++;
                }

                const char *start = p;
                while (*p != '\0' && *p != ';' && *p != ',')
                {
                        p++;
                }

                const char *end = p;
                while (end > start && end[-1] == ' ')
                {
                        end--;
                }

                if (end > start)
                {
                        size_t pat_len = (size_t)(end - start);
                        char *pat = jenview_sys_malloc(pat_len + 1);
                        if (pat)
                        {
                                jenview_sys_memcpy(pat, start, pat_len);
                                pat[pat_len] = '\0';
                                gtk_file_filter_add_pattern(ff, pat);
                                jenview_sys_free(pat);
                                added_any = true;
                        }
                }
        }

        if (added_any)
        {
                gtk_file_chooser_add_filter(chooser, ff);

                GtkFileFilter *all = gtk_file_filter_new();
                gtk_file_filter_set_name(all, "All Files");
                gtk_file_filter_add_pattern(all, "*");
                gtk_file_chooser_add_filter(chooser, all);
        }
        else
        {
                g_object_ref_sink(ff);
                g_object_unref(ff);
        }
}


static bool run_file_dialog(
        jenview_os_state *os,
        GtkFileChooserAction action,
        const char *title,
        const char *default_title,
        const char *accept_label,
        const char *default_name,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        if (!os || !out_path || out_size == 0)
        {
                return false;
        }

        out_path[0] = '\0';
        maybe_enable_xdg_portal();

        const char *final_title = (title && title[0] != '\0') ? title : default_title;
        GtkWindow *parent = os->window ? GTK_WINDOW(os->window) : NULL;

        GtkFileChooserNative *native = gtk_file_chooser_native_new(
                final_title,
                parent,
                action,
                accept_label,
                "_Cancel"
        );
        if (!native)
        {
                return false;
        }

        GtkFileChooser *chooser = GTK_FILE_CHOOSER(native);

        if (action == GTK_FILE_CHOOSER_ACTION_SAVE)
        {
                gtk_file_chooser_set_do_overwrite_confirmation(chooser, TRUE);
                if (default_name && default_name[0] != '\0')
                {
                        gtk_file_chooser_set_current_name(chooser, default_name);
                }
        }

        if (action != GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER)
        {
                apply_file_filter(chooser, filter);
        }

        gint response = gtk_native_dialog_run(GTK_NATIVE_DIALOG(native));
        bool ok = false;

        if (response == GTK_RESPONSE_ACCEPT)
        {
                char *filename = gtk_file_chooser_get_filename(chooser);
                if (filename)
                {
                        size_t len = jenview_sys_strlen(filename);
                        if (len < out_size)
                        {
                                jenview_sys_memcpy(out_path, filename, len + 1);
                                ok = true;
                        }
                        else
                        {
                                jenview_sys_set_error("selected path exceeds output buffer size");
                        }
                        g_free(filename);
                }
                else
                {
                        jenview_sys_set_error("failed to retrieve selected path");
                }
        }
        else
        {
                jenview_sys_set_error("dialog cancelled");
        }

        g_object_unref(native);
        return ok;
}


bool jenview_os_dialog_open_file(
        jenview_os_state *os,
        const char *title,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        return run_file_dialog(
                os,
                GTK_FILE_CHOOSER_ACTION_OPEN,
                title,
                "Open File",
                "_Open",
                NULL,
                filter,
                out_path,
                out_size
        );
}


bool jenview_os_dialog_save_file(
        jenview_os_state *os,
        const char *title,
        const char *default_name,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        return run_file_dialog(
                os,
                GTK_FILE_CHOOSER_ACTION_SAVE,
                title,
                "Save File",
                "_Save",
                default_name,
                filter,
                out_path,
                out_size
        );
}


bool jenview_os_dialog_pick_folder(
        jenview_os_state *os,
        const char *title,
        char *out_path,
        size_t out_size
)
{
        return run_file_dialog(
                os,
                GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
                title,
                "Select Folder",
                "_Select",
                NULL,
                NULL,
                out_path,
                out_size
        );
}

#else

typedef int jenview_linux_unused;

#endif
