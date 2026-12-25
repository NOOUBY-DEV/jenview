#include "os-bindings.h"
#include "../syswrap.h"

#include <gtk/gtk.h>
#include <webkit2/webkit2.h>




static const char *BRIDGE_HANDLER_NAME = "jenview";
static const char *BRIDGE_SIGNAL_NAME = "script-message-received::jenview";
static const char *BRIDGE_INIT_SCRIPT =
        "window.jenview_send = function(msg) {"
        "    window.webkit.messageHandlers.jenview.postMessage(String(msg));"
        "};"
        "window.jenview_call = function(name, arg) {"
        "    var payload = (arg === undefined || arg === null) ? '' : String(arg);"
        "    window.jenview_send(String(name) + '\\n' + payload);"
        "};";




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
        bool is_running;
};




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
                return NULL;
        }

        jenview_os_state *os = jenview_sys_calloc(1, sizeof(jenview_os_state));
        if (!os)
        {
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
                return false;
        }

        g_mutex_lock(&gate->lock);
        if (!gate->alive)
        {
                g_mutex_unlock(&gate->lock);
                jenview_sys_free(task);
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
