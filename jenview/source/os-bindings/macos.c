#if defined(__APPLE__)

#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#include <dispatch/dispatch.h>
#include <float.h>
#include <pthread.h>

#include "os-bindings.h"
#include "../syswrap.h"




static NSString *const BRIDGE_HANDLER_NAME = @"jenview";

static NSString *const BRIDGE_INIT_SCRIPT =
        @"(function() {"
        @"    var next_id = 1;"
        @"    var pending = Object.create(null);"
        @"    window.jenview_send = function(msg) {"
        @"        window.webkit.messageHandlers.jenview.postMessage(String(msg));"
        @"    };"
        @"    window.jenview_call = function(name, arg) {"
        @"        var payload = (arg === undefined || arg === null) ? '' : String(arg);"
        @"        window.jenview_send(String(name) + '\\n' + payload);"
        @"    };"
        @"    window.jenview_invoke = function(name, arg) {"
        @"        var fn_name = (name === undefined || name === null) ? '' : String(name);"
        @"        if (!fn_name || fn_name.indexOf('\\n') !== -1 || fn_name.indexOf('\\r') !== -1) {"
        @"            return Promise.reject(new Error('Invalid invoke handler name'));"
        @"        }"
        @"        var payload = (arg === undefined || arg === null) ? '' : String(arg);"
        @"        var id = String(next_id++);"
        @"        return new Promise(function(resolve, reject) {"
        @"            pending[id] = { resolve: resolve, reject: reject };"
        @"            window.jenview_send('\\r' + id + '\\n' + fn_name + '\\n' + payload);"
        @"        });"
        @"    };"
        @"    window.__jenview_reply = function(id, ok, payload) {"
        @"        var entry = pending[id];"
        @"        if (!entry) return;"
        @"        delete pending[id];"
        @"        if (ok) {"
        @"            entry.resolve(payload);"
        @"        } else {"
        @"            entry.reject(new Error(payload));"
        @"        }"
        @"    };"
        @"})();";


typedef struct jenview_dispatch_gate
{
        pthread_mutex_t lock;
        int refcount;
        bool alive;
} jenview_dispatch_gate;


@class JenviewDelegate;

struct jenview_os_state
{
        NSWindow *window;
        WKWebView *webview;
        WKUserContentController *content_controller;
        JenviewDelegate *delegate;
        jenview_dispatch_gate *dispatch_gate;
        jenview_os_asset_fn asset_cb;
        jenview_os_message_fn message_cb;
        jenview_os_ready_fn ready_cb;
        jenview_os_close_fn close_cb;
        void *user_data;
        bool external_links;
        bool is_running;
};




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


static void dispatch_gate_close(jenview_dispatch_gate *gate)
{
        if (!gate)
        {
                return;
        }

        pthread_mutex_lock(&gate->lock);
        gate->alive = false;
        pthread_mutex_unlock(&gate->lock);
}


static void dispatch_gate_unref(jenview_dispatch_gate *gate)
{
        if (!gate)
        {
                return;
        }

        bool should_free = false;

        pthread_mutex_lock(&gate->lock);
        gate->refcount--;
        should_free = (gate->refcount == 0);
        pthread_mutex_unlock(&gate->lock);

        if (should_free)
        {
                pthread_mutex_destroy(&gate->lock);
                jenview_sys_free(gate);
        }
}


static void stop_app_loop(void)
{
        [NSApp stop:nil];

        NSEvent *wake = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                           location:NSMakePoint(0, 0)
                                      modifierFlags:0
                                          timestamp:0
                                       windowNumber:0
                                            context:nil
                                            subtype:0
                                              data1:0
                                              data2:0];
        if (wake)
        {
                [NSApp postEvent:wake atStart:YES];
        }
}




@interface JenviewDelegate : NSObject <
        NSWindowDelegate,
        WKScriptMessageHandler,
        WKURLSchemeHandler,
        WKNavigationDelegate,
        WKUIDelegate
>
@property (nonatomic, assign) jenview_os_state *os;
@end


@implementation JenviewDelegate

- (BOOL)windowShouldClose:(NSWindow *)sender
{
        (void)sender;
        if (self.os && self.os->close_cb)
        {
                return self.os->close_cb(self.os->user_data) ? YES : NO;
        }
        return YES;
}

- (void)windowWillClose:(NSNotification *)notification
{
        (void)notification;
        if (!self.os)
        {
                return;
        }

        dispatch_gate_close(self.os->dispatch_gate);
        self.os->window = nil;
        self.os->webview = nil;

        if (self.os->is_running)
        {
                self.os->is_running = false;
                stop_app_loop();
        }
}

- (void)userContentController:(WKUserContentController *)userContentController
      didReceiveScriptMessage:(WKScriptMessage *)message
{
        (void)userContentController;
        if (!self.os || !self.os->message_cb)
        {
                return;
        }

        if ([message.body isKindOfClass:[NSString class]])
        {
                NSString *body = (NSString *)message.body;
                const char *utf8 = [body UTF8String];
                if (utf8)
                {
                        self.os->message_cb(utf8, self.os->user_data);
                }
        }
}

- (void)webView:(WKWebView *)webView startURLSchemeTask:(id<WKURLSchemeTask>)urlSchemeTask
{
        (void)webView;
        NSURL *url = urlSchemeTask.request.URL;
        const char *uri = url.absoluteString.UTF8String;
        jenview_os_asset asset = { 0 };

        if (self.os && self.os->asset_cb && uri && self.os->asset_cb(uri, &asset, self.os->user_data))
        {
                NSString *mime = asset.mime_type
                        ? [NSString stringWithUTF8String:asset.mime_type]
                        : @"application/octet-stream";

                NSDictionary *headers = @{
                        @"Content-Type": mime,
                        @"Access-Control-Allow-Origin": @"*",
                        @"Content-Length": [NSString stringWithFormat:@"%zu", asset.size]
                };

                NSHTTPURLResponse *response = [[NSHTTPURLResponse alloc]
                        initWithURL:url
                         statusCode:200
                        HTTPVersion:@"HTTP/1.1"
                       headerFields:headers];

                NSData *data = (asset.size > 0 && asset.data)
                        ? [NSData dataWithBytes:asset.data length:asset.size]
                        : [NSData data];

                [urlSchemeTask didReceiveResponse:response];
                [urlSchemeTask didReceiveData:data];
                [urlSchemeTask didFinish];
                return;
        }

        NSHTTPURLResponse *not_found = [[NSHTTPURLResponse alloc]
                initWithURL:url
                 statusCode:404
                HTTPVersion:@"HTTP/1.1"
               headerFields:@{ @"Content-Type": @"text/plain" }];

        [urlSchemeTask didReceiveResponse:not_found];
        [urlSchemeTask didReceiveData:[NSData data]];
        [urlSchemeTask didFinish];
}

- (void)webView:(WKWebView *)webView stopURLSchemeTask:(id<WKURLSchemeTask>)urlSchemeTask
{
        (void)webView;
        (void)urlSchemeTask;
}

- (void)webView:(WKWebView *)webView didFinishNavigation:(WKNavigation *)navigation
{
        (void)webView;
        (void)navigation;
        if (self.os && self.os->ready_cb)
        {
                self.os->ready_cb(self.os->user_data);
        }
}

- (void)webView:(WKWebView *)webView
        decidePolicyForNavigationAction:(WKNavigationAction *)navigationAction
        decisionHandler:(void (^)(WKNavigationActionPolicy))decisionHandler
{
        (void)webView;

        if (self.os && self.os->external_links &&
                navigationAction.navigationType == WKNavigationTypeLinkActivated)
        {
                NSURL *url = navigationAction.request.URL;
                const char *uri = url.absoluteString.UTF8String;
                if (uri && uri_has_external_scheme(uri))
                {
                        [[NSWorkspace sharedWorkspace] openURL:url];
                        decisionHandler(WKNavigationActionPolicyCancel);
                        return;
                }
        }

        decisionHandler(WKNavigationActionPolicyAllow);
}

- (WKWebView *)webView:(WKWebView *)webView
        createWebViewWithConfiguration:(WKWebViewConfiguration *)configuration
                   forNavigationAction:(WKNavigationAction *)navigationAction
                        windowFeatures:(WKWindowFeatures *)windowFeatures
{
        (void)webView;
        (void)configuration;
        (void)windowFeatures;

        if (self.os && self.os->external_links && navigationAction.request.URL)
        {
                NSURL *url = navigationAction.request.URL;
                const char *uri = url.absoluteString.UTF8String;
                if (uri && uri_has_external_scheme(uri))
                {
                        [[NSWorkspace sharedWorkspace] openURL:url];
                }
        }

        return nil;
}

@end




jenview_os_state *jenview_os_create(const jenview_os_config *config)
{
        if (!config)
        {
                jenview_sys_set_error("invalid OS configuration");
                return NULL;
        }

        @autoreleasepool
        {
                [NSApplication sharedApplication];
                [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];

                jenview_os_state *os = (jenview_os_state *)jenview_sys_calloc(1, sizeof(jenview_os_state));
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

                os->dispatch_gate = (jenview_dispatch_gate *)jenview_sys_calloc(1, sizeof(jenview_dispatch_gate));
                if (!os->dispatch_gate)
                {
                        jenview_sys_set_error("out of memory");
                        jenview_sys_free(os);
                        return NULL;
                }

                pthread_mutex_init(&os->dispatch_gate->lock, NULL);
                os->dispatch_gate->refcount = 1;
                os->dispatch_gate->alive = true;

                os->delegate = [[JenviewDelegate alloc] init];
                os->delegate.os = os;

                WKWebViewConfiguration *wk_config = [[WKWebViewConfiguration alloc] init];
                os->content_controller = [[WKUserContentController alloc] init];

                [os->content_controller addScriptMessageHandler:os->delegate name:BRIDGE_HANDLER_NAME];

                WKUserScript *init_script = [[WKUserScript alloc]
                        initWithSource:BRIDGE_INIT_SCRIPT
                         injectionTime:WKUserScriptInjectionTimeAtDocumentStart
                      forMainFrameOnly:NO];
                [os->content_controller addUserScript:init_script];
                wk_config.userContentController = os->content_controller;

                if (config->uri_scheme && config->asset_cb)
                {
                        NSString *scheme = [NSString stringWithUTF8String:config->uri_scheme];
                        [wk_config setURLSchemeHandler:os->delegate forURLScheme:scheme];
                }

                [wk_config.preferences setValue:@NO forKey:@"developerExtrasEnabled"];

                NSRect frame = NSMakeRect(0, 0, (CGFloat)config->width, (CGFloat)config->height);
                NSWindowStyleMask style = NSWindowStyleMaskTitled |
                        NSWindowStyleMaskClosable |
                        NSWindowStyleMaskMiniaturizable |
                        NSWindowStyleMaskResizable;

                os->window = [[NSWindow alloc]
                        initWithContentRect:frame
                                  styleMask:style
                                    backing:NSBackingStoreBuffered
                                      defer:NO];

                NSString *title = [NSString stringWithUTF8String:(config->title ? config->title : "jenview")];
                [os->window setTitle:(title ? title : @"jenview")];
                [os->window center];
                [os->window setDelegate:os->delegate];
                [os->window setReleasedWhenClosed:NO];

                os->webview = [[WKWebView alloc] initWithFrame:os->window.contentView.bounds
                                                 configuration:wk_config];
                os->webview.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
                os->webview.navigationDelegate = os->delegate;
                os->webview.UIDelegate = os->delegate;

                if (@available(macOS 13.3, *))
                {
                        os->webview.inspectable = NO;
                }

                [os->window setContentView:os->webview];
                return os;
        }
}


void jenview_os_destroy(jenview_os_state *os)
{
        if (!os)
        {
                return;
        }

        @autoreleasepool
        {
                os->asset_cb = NULL;
                os->message_cb = NULL;
                os->ready_cb = NULL;
                os->close_cb = NULL;
                dispatch_gate_close(os->dispatch_gate);

                if (os->is_running)
                {
                        os->is_running = false;
                        stop_app_loop();
                }

                if (os->delegate)
                {
                        os->delegate.os = NULL;
                }

                if (os->content_controller)
                {
                        [os->content_controller removeScriptMessageHandlerForName:BRIDGE_HANDLER_NAME];
                        os->content_controller = nil;
                }

                if (os->webview)
                {
                        os->webview.navigationDelegate = nil;
                        os->webview.UIDelegate = nil;
                        os->webview = nil;
                }

                if (os->window)
                {
                        [os->window setDelegate:nil];
                        [os->window close];
                        os->window = nil;
                }

                os->delegate = nil;

                if (os->dispatch_gate)
                {
                        dispatch_gate_unref(os->dispatch_gate);
                        os->dispatch_gate = NULL;
                }

                jenview_sys_free(os);
        }
}


void jenview_os_run(jenview_os_state *os)
{
        if (!os || !os->window || os->is_running)
        {
                return;
        }

        @autoreleasepool
        {
                [os->window makeKeyAndOrderFront:nil];
                [NSApp activateIgnoringOtherApps:YES];
                os->is_running = true;
                [NSApp run];
                os->is_running = false;
        }
}


void jenview_os_stop(jenview_os_state *os)
{
        if (!os || !os->is_running)
        {
                return;
        }

        os->is_running = false;
        stop_app_loop();
}


bool jenview_os_dispatch(jenview_os_state *os, jenview_os_dispatch_fn fn, void *user_data)
{
        if (!os || !os->dispatch_gate || !fn)
        {
                jenview_sys_set_error("cannot dispatch");
                return false;
        }

        jenview_dispatch_gate *gate = os->dispatch_gate;

        pthread_mutex_lock(&gate->lock);
        if (!gate->alive)
        {
                pthread_mutex_unlock(&gate->lock);
                jenview_sys_set_error("cannot dispatch after window close");
                return false;
        }

        gate->refcount++;
        pthread_mutex_unlock(&gate->lock);

        dispatch_async(dispatch_get_main_queue(), ^{
                bool should_run = false;

                pthread_mutex_lock(&gate->lock);
                should_run = gate->alive;
                pthread_mutex_unlock(&gate->lock);

                if (should_run)
                {
                        fn(user_data);
                }

                dispatch_gate_unref(gate);
        });

        return true;
}


void jenview_os_navigate(jenview_os_state *os, const char *url)
{
        if (!os || !os->webview || !url)
        {
                return;
        }

        @autoreleasepool
        {
                NSString *ns_url = [NSString stringWithUTF8String:url];
                NSURL *target = ns_url ? [NSURL URLWithString:ns_url] : nil;
                if (target)
                {
                        NSURLRequest *req = [NSURLRequest requestWithURL:target];
                        [os->webview loadRequest:req];
                }
        }
}


void jenview_os_eval_js(jenview_os_state *os, const char *script)
{
        if (!os || !os->webview || !script)
        {
                return;
        }

        @autoreleasepool
        {
                NSString *ns_script = [NSString stringWithUTF8String:script];
                if (ns_script)
                {
                        [os->webview evaluateJavaScript:ns_script completionHandler:nil];
                }
        }
}


void jenview_os_set_title(jenview_os_state *os, const char *title)
{
        if (!os || !os->window || !title)
        {
                return;
        }

        @autoreleasepool
        {
                NSString *ns_title = [NSString stringWithUTF8String:title];
                if (ns_title)
                {
                        [os->window setTitle:ns_title];
                }
        }
}


void jenview_os_set_size(jenview_os_state *os, int width, int height)
{
        if (!os || !os->window)
        {
                return;
        }

        @autoreleasepool
        {
                [os->window setContentSize:NSMakeSize((CGFloat)width, (CGFloat)height)];
        }
}


void jenview_os_set_min_size(jenview_os_state *os, int width, int height)
{
        if (!os || !os->window)
        {
                return;
        }

        @autoreleasepool
        {
                if (width > 0 && height > 0)
                {
                        [os->window setContentMinSize:NSMakeSize((CGFloat)width, (CGFloat)height)];
                }
                else
                {
                        [os->window setContentMinSize:NSZeroSize];
                }
        }
}


void jenview_os_set_max_size(jenview_os_state *os, int width, int height)
{
        if (!os || !os->window)
        {
                return;
        }

        @autoreleasepool
        {
                if (width > 0 && height > 0)
                {
                        [os->window setContentMaxSize:NSMakeSize((CGFloat)width, (CGFloat)height)];
                }
                else
                {
                        [os->window setContentMaxSize:NSMakeSize(FLT_MAX, FLT_MAX)];
                }
        }
}


void jenview_os_set_resizable(jenview_os_state *os, bool resizable)
{
        if (!os || !os->window)
        {
                return;
        }

        @autoreleasepool
        {
                NSWindowStyleMask mask = [os->window styleMask];
                if (resizable)
                {
                        mask |= NSWindowStyleMaskResizable;
                }
                else
                {
                        mask &= ~NSWindowStyleMaskResizable;
                }
                [os->window setStyleMask:mask];
        }
}


void jenview_os_set_fullscreen(jenview_os_state *os, bool fullscreen)
{
        if (!os || !os->window)
        {
                return;
        }

        @autoreleasepool
        {
                bool is_fs = (([os->window styleMask] & NSWindowStyleMaskFullScreen) != 0);
                if (is_fs != fullscreen)
                {
                        [os->window toggleFullScreen:nil];
                }
        }
}


void jenview_os_set_maximized(jenview_os_state *os, bool maximized)
{
        if (!os || !os->window)
        {
                return;
        }

        @autoreleasepool
        {
                bool is_zoomed = ([os->window isZoomed] != NO);
                if (is_zoomed != maximized)
                {
                        [os->window zoom:nil];
                }
        }
}


void jenview_os_minimize(jenview_os_state *os)
{
        if (!os || !os->window)
        {
                return;
        }

        @autoreleasepool
        {
                [os->window miniaturize:nil];
        }
}


bool jenview_os_set_icon_mem(jenview_os_state *os, const void *data, size_t size)
{
        if (!os || !data || size == 0)
        {
                jenview_sys_set_error("invalid icon buffer");
                return false;
        }

        @autoreleasepool
        {
                NSData *ns_data = [NSData dataWithBytes:data length:size];
                NSImage *image = [[NSImage alloc] initWithData:ns_data];
                if (!image || ![image isValid])
                {
                        jenview_sys_set_error("failed to decode icon image");
                        return false;
                }

                [NSApp setApplicationIconImage:image];
                return true;
        }
}


void jenview_os_set_devtools(jenview_os_state *os, bool enabled)
{
        if (!os || !os->webview)
        {
                return;
        }

        @autoreleasepool
        {
                [os->webview.configuration.preferences setValue:@(enabled) forKey:@"developerExtrasEnabled"];
                if (@available(macOS 13.3, *))
                {
                        os->webview.inspectable = enabled ? YES : NO;
                }
        }
}


void jenview_os_set_external_links(jenview_os_state *os, bool enabled)
{
        if (!os)
        {
                return;
        }

        os->external_links = enabled;
}


bool jenview_os_open_url(jenview_os_state *os, const char *url)
{
        if (!os || !url || !uri_has_external_scheme(url))
        {
                jenview_sys_set_error("invalid external URL");
                return false;
        }

        @autoreleasepool
        {
                NSString *ns_url = [NSString stringWithUTF8String:url];
                NSURL *target = ns_url ? [NSURL URLWithString:ns_url] : nil;
                if (!target || ![[NSWorkspace sharedWorkspace] openURL:target])
                {
                        jenview_sys_set_error("failed to open URL with system browser");
                        return false;
                }

                return true;
        }
}


static void apply_macos_filter(NSSavePanel *panel, const char *filter)
{
        if (!panel || !filter || filter[0] == '\0')
        {
                return;
        }

        const char *pipe = jenview_sys_strchr(filter, '|');
        const char *patterns = pipe ? (pipe + 1) : filter;
        NSMutableArray<NSString *> *exts = [NSMutableArray array];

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

                /* Extract extension from patterns like "*.png" or ".png" */
                while (start < end && (*start == '*' || *start == '.'))
                {
                        start++;
                }

                if (end > start && !(end - start == 1 && *start == '*'))
                {
                        NSString *ext = [[NSString alloc] initWithBytes:start
                                                                 length:(NSUInteger)(end - start)
                                                               encoding:NSUTF8StringEncoding];
                        if (ext)
                        {
                                [exts addObject:ext];
                        }
                }
        }

        if (exts.count > 0)
        {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
                [panel setAllowedFileTypes:exts];
#pragma clang diagnostic pop
                [panel setAllowsOtherFileTypes:YES];
        }
}


static bool copy_panel_result(NSSavePanel *panel, char *out_path, size_t out_size)
{
        if ([panel runModal] != NSModalResponseOK)
        {
                jenview_sys_set_error("dialog cancelled");
                return false;
        }

        NSURL *url = [panel URL];
        const char *path = url.path.UTF8String;
        if (!path)
        {
                jenview_sys_set_error("failed to retrieve selected path");
                return false;
        }

        size_t len = jenview_sys_strlen(path);
        if (len >= out_size)
        {
                jenview_sys_set_error("selected path exceeds output buffer size");
                return false;
        }

        jenview_sys_memcpy(out_path, path, len + 1);
        return true;
}


bool jenview_os_dialog_open_file(
        jenview_os_state *os,
        const char *title,
        const char *filter,
        char *out_path,
        size_t out_size
)
{
        if (!os || !out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        out_path[0] = '\0';

        @autoreleasepool
        {
                NSOpenPanel *panel = [NSOpenPanel openPanel];
                [panel setCanChooseFiles:YES];
                [panel setCanChooseDirectories:NO];
                [panel setAllowsMultipleSelection:NO];

                if (title && title[0] != '\0')
                {
                        NSString *ns_title = [NSString stringWithUTF8String:title];
                        if (ns_title)
                        {
                                [panel setTitle:ns_title];
                        }
                }

                apply_macos_filter(panel, filter);
                return copy_panel_result(panel, out_path, out_size);
        }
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
        if (!os || !out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        out_path[0] = '\0';

        @autoreleasepool
        {
                NSSavePanel *panel = [NSSavePanel savePanel];

                if (title && title[0] != '\0')
                {
                        NSString *ns_title = [NSString stringWithUTF8String:title];
                        if (ns_title)
                        {
                                [panel setTitle:ns_title];
                        }
                }

                if (default_name && default_name[0] != '\0')
                {
                        NSString *ns_name = [NSString stringWithUTF8String:default_name];
                        if (ns_name)
                        {
                                [panel setNameFieldStringValue:ns_name];
                        }
                }

                apply_macos_filter(panel, filter);
                return copy_panel_result(panel, out_path, out_size);
        }
}


bool jenview_os_dialog_pick_folder(
        jenview_os_state *os,
        const char *title,
        char *out_path,
        size_t out_size
)
{
        if (!os || !out_path || out_size == 0)
        {
                jenview_sys_set_error("invalid output path buffer");
                return false;
        }

        out_path[0] = '\0';

        @autoreleasepool
        {
                NSOpenPanel *panel = [NSOpenPanel openPanel];
                [panel setCanChooseFiles:NO];
                [panel setCanChooseDirectories:YES];
                [panel setAllowsMultipleSelection:NO];

                if (title && title[0] != '\0')
                {
                        NSString *ns_title = [NSString stringWithUTF8String:title];
                        if (ns_title)
                        {
                                [panel setTitle:ns_title];
                        }
                }

                return copy_panel_result(panel, out_path, out_size);
        }
}

#else

typedef int jenview_macos_unused;

#endif
