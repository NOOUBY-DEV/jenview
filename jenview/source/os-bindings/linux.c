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




struct jenview_os_state
{
        GtkWidget *window;
        GtkWidget *webview;
        WebKitWebContext *context;
        WebKitUserContentManager *content_manager;
        jenview_os_asset_fn asset_cb;
        jenview_os_message_fn message_cb;
        void *user_data;
        bool is_running;
};




static void on_window_destroy(GtkWidget *widget, gpointer user_data)
{
        (void)widget;
        jenview_os_state *os = (jenview_os_state *)user_data;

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
                GInputStream *stream = g_memory_input_stream_new_from_data(
                        asset.data,
                        (gssize)asset.size,
                        NULL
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

        if (os->window)
        {
                g_signal_handlers_disconnect_by_data(os->window, os);
                gtk_widget_destroy(os->window);
                os->window = NULL;
                os->webview = NULL;

                while (gtk_events_pending())
                {
                        gtk_main_iteration();
                }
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
