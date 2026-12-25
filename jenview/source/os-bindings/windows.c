#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef COBJMACROS
#define COBJMACROS
#endif

#include "os-bindings.h"
#include "../syswrap.h"

#include <initguid.h>
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>




/* ============================================================================
 * Minimal WebView2 1.0 C COM Interface Definitions (zero external SDK needed)
 * ============================================================================ */

typedef struct EventRegistrationToken
{
        int64_t value;
} EventRegistrationToken;

typedef enum COREWEBVIEW2_WEB_RESOURCE_CONTEXT
{
        COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL = 0
} COREWEBVIEW2_WEB_RESOURCE_CONTEXT;

typedef struct ICoreWebView2 ICoreWebView2;
typedef struct ICoreWebView2Controller ICoreWebView2Controller;
typedef struct ICoreWebView2Environment ICoreWebView2Environment;
typedef struct ICoreWebView2Settings ICoreWebView2Settings;
typedef struct ICoreWebView2WebResourceRequest ICoreWebView2WebResourceRequest;
typedef struct ICoreWebView2WebResourceResponse ICoreWebView2WebResourceResponse;
typedef struct ICoreWebView2WebResourceRequestedEventArgs ICoreWebView2WebResourceRequestedEventArgs;
typedef struct ICoreWebView2WebMessageReceivedEventArgs ICoreWebView2WebMessageReceivedEventArgs;
typedef struct ICoreWebView2NavigationStartingEventArgs ICoreWebView2NavigationStartingEventArgs;
typedef struct ICoreWebView2NavigationCompletedEventArgs ICoreWebView2NavigationCompletedEventArgs;
typedef struct ICoreWebView2NewWindowRequestedEventArgs ICoreWebView2NewWindowRequestedEventArgs;

typedef struct ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler
        ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler;
typedef struct ICoreWebView2CreateCoreWebView2ControllerCompletedHandler
        ICoreWebView2CreateCoreWebView2ControllerCompletedHandler;
typedef struct ICoreWebView2WebResourceRequestedEventHandler
        ICoreWebView2WebResourceRequestedEventHandler;
typedef struct ICoreWebView2WebMessageReceivedEventHandler
        ICoreWebView2WebMessageReceivedEventHandler;
typedef struct ICoreWebView2NavigationStartingEventHandler
        ICoreWebView2NavigationStartingEventHandler;
typedef struct ICoreWebView2NavigationCompletedEventHandler
        ICoreWebView2NavigationCompletedEventHandler;
typedef struct ICoreWebView2NewWindowRequestedEventHandler
        ICoreWebView2NewWindowRequestedEventHandler;


typedef struct ICoreWebView2EnvironmentVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2Environment *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2Environment *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2Environment *This);
        HRESULT (STDMETHODCALLTYPE *CreateCoreWebView2Controller)(
                ICoreWebView2Environment *This,
                HWND parentWindow,
                ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *handler
        );
        HRESULT (STDMETHODCALLTYPE *CreateWebResourceResponse)(
                ICoreWebView2Environment *This,
                IStream *content,
                int statusCode,
                LPCWSTR reasonPhrase,
                LPCWSTR headers,
                ICoreWebView2WebResourceResponse **response
        );
        HRESULT (STDMETHODCALLTYPE *get_BrowserVersionString)(ICoreWebView2Environment *This, LPWSTR *versionInfo);
        HRESULT (STDMETHODCALLTYPE *add_NewBrowserVersionAvailable)(ICoreWebView2Environment *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_NewBrowserVersionAvailable)(ICoreWebView2Environment *This, EventRegistrationToken token);
} ICoreWebView2EnvironmentVtbl;

struct ICoreWebView2Environment
{
        const ICoreWebView2EnvironmentVtbl *lpVtbl;
};


typedef struct ICoreWebView2ControllerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2Controller *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2Controller *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2Controller *This);
        HRESULT (STDMETHODCALLTYPE *get_IsVisible)(ICoreWebView2Controller *This, BOOL *isVisible);
        HRESULT (STDMETHODCALLTYPE *put_IsVisible)(ICoreWebView2Controller *This, BOOL isVisible);
        HRESULT (STDMETHODCALLTYPE *get_Bounds)(ICoreWebView2Controller *This, RECT *bounds);
        HRESULT (STDMETHODCALLTYPE *put_Bounds)(ICoreWebView2Controller *This, RECT bounds);
        HRESULT (STDMETHODCALLTYPE *get_ZoomFactor)(ICoreWebView2Controller *This, double *zoomFactor);
        HRESULT (STDMETHODCALLTYPE *put_ZoomFactor)(ICoreWebView2Controller *This, double zoomFactor);
        HRESULT (STDMETHODCALLTYPE *add_ZoomFactorChanged)(ICoreWebView2Controller *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_ZoomFactorChanged)(ICoreWebView2Controller *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *SetBoundsAndZoomFactor)(ICoreWebView2Controller *This, RECT bounds, double zoomFactor);
        HRESULT (STDMETHODCALLTYPE *MoveFocus)(ICoreWebView2Controller *This, int reason);
        HRESULT (STDMETHODCALLTYPE *add_MoveFocusRequested)(ICoreWebView2Controller *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_MoveFocusRequested)(ICoreWebView2Controller *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_GotFocus)(ICoreWebView2Controller *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_GotFocus)(ICoreWebView2Controller *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_LostFocus)(ICoreWebView2Controller *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_LostFocus)(ICoreWebView2Controller *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_AcceleratorKeyPressed)(ICoreWebView2Controller *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_AcceleratorKeyPressed)(ICoreWebView2Controller *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *get_ParentWindow)(ICoreWebView2Controller *This, HWND *parentWindow);
        HRESULT (STDMETHODCALLTYPE *put_ParentWindow)(ICoreWebView2Controller *This, HWND parentWindow);
        HRESULT (STDMETHODCALLTYPE *NotifyParentWindowPositionChanged)(ICoreWebView2Controller *This);
        HRESULT (STDMETHODCALLTYPE *Close)(ICoreWebView2Controller *This);
        HRESULT (STDMETHODCALLTYPE *get_CoreWebView2)(ICoreWebView2Controller *This, ICoreWebView2 **coreWebView2);
} ICoreWebView2ControllerVtbl;

struct ICoreWebView2Controller
{
        const ICoreWebView2ControllerVtbl *lpVtbl;
};


typedef struct ICoreWebView2SettingsVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2Settings *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2Settings *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2Settings *This);
        HRESULT (STDMETHODCALLTYPE *get_IsScriptEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_IsScriptEnabled)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_IsWebMessageEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_IsWebMessageEnabled)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_AreDefaultScriptDialogsEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_AreDefaultScriptDialogsEnabled)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_IsStatusBarEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_IsStatusBarEnabled)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_AreDevToolsEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_AreDevToolsEnabled)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_AreDefaultContextMenusEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_AreDefaultContextMenusEnabled)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_AreHostObjectsAllowed)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_AreHostObjectsAllowed)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_IsZoomControlEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_IsZoomControlEnabled)(ICoreWebView2Settings *This, BOOL value);
        HRESULT (STDMETHODCALLTYPE *get_IsBuiltInErrorPageEnabled)(ICoreWebView2Settings *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *put_IsBuiltInErrorPageEnabled)(ICoreWebView2Settings *This, BOOL value);
} ICoreWebView2SettingsVtbl;

struct ICoreWebView2Settings
{
        const ICoreWebView2SettingsVtbl *lpVtbl;
};


typedef struct ICoreWebView2Vtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2 *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2 *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2 *This);
        HRESULT (STDMETHODCALLTYPE *get_Settings)(ICoreWebView2 *This, ICoreWebView2Settings **settings);
        HRESULT (STDMETHODCALLTYPE *get_Source)(ICoreWebView2 *This, LPWSTR *uri);
        HRESULT (STDMETHODCALLTYPE *Navigate)(ICoreWebView2 *This, LPCWSTR uri);
        HRESULT (STDMETHODCALLTYPE *NavigateToString)(ICoreWebView2 *This, LPCWSTR htmlContent);
        HRESULT (STDMETHODCALLTYPE *add_NavigationStarting)(ICoreWebView2 *This, ICoreWebView2NavigationStartingEventHandler *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_NavigationStarting)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_ContentLoading)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_ContentLoading)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_SourceChanged)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_SourceChanged)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_HistoryChanged)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_HistoryChanged)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_NavigationCompleted)(ICoreWebView2 *This, ICoreWebView2NavigationCompletedEventHandler *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_NavigationCompleted)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_FrameNavigationStarting)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_FrameNavigationStarting)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_FrameNavigationCompleted)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_FrameNavigationCompleted)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_ScriptDialogOpening)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_ScriptDialogOpening)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_PermissionRequested)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_PermissionRequested)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_ProcessFailed)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_ProcessFailed)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *AddScriptToExecuteOnDocumentCreated)(ICoreWebView2 *This, LPCWSTR javaScript, void *handler);
        HRESULT (STDMETHODCALLTYPE *RemoveScriptToExecuteOnDocumentCreated)(ICoreWebView2 *This, LPCWSTR id);
        HRESULT (STDMETHODCALLTYPE *ExecuteScript)(ICoreWebView2 *This, LPCWSTR javaScript, void *handler);
        HRESULT (STDMETHODCALLTYPE *CapturePreview)(ICoreWebView2 *This, int imageFormat, IStream *imageStream, void *handler);
        HRESULT (STDMETHODCALLTYPE *Reload)(ICoreWebView2 *This);
        HRESULT (STDMETHODCALLTYPE *PostWebMessageAsJson)(ICoreWebView2 *This, LPCWSTR webMessageAsJson);
        HRESULT (STDMETHODCALLTYPE *PostWebMessageAsString)(ICoreWebView2 *This, LPCWSTR webMessageAsString);
        HRESULT (STDMETHODCALLTYPE *add_WebMessageReceived)(ICoreWebView2 *This, ICoreWebView2WebMessageReceivedEventHandler *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_WebMessageReceived)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *CallDevToolsProtocolMethod)(ICoreWebView2 *This, LPCWSTR methodName, LPCWSTR parametersAsJson, void *handler);
        HRESULT (STDMETHODCALLTYPE *get_BrowserProcessId)(ICoreWebView2 *This, UINT32 *value);
        HRESULT (STDMETHODCALLTYPE *get_CanGoBack)(ICoreWebView2 *This, BOOL *canGoBack);
        HRESULT (STDMETHODCALLTYPE *get_CanGoForward)(ICoreWebView2 *This, BOOL *canGoForward);
        HRESULT (STDMETHODCALLTYPE *GoBack)(ICoreWebView2 *This);
        HRESULT (STDMETHODCALLTYPE *GoForward)(ICoreWebView2 *This);
        HRESULT (STDMETHODCALLTYPE *GetDevToolsProtocolEventReceiver)(ICoreWebView2 *This, LPCWSTR eventName, void **receiver);
        HRESULT (STDMETHODCALLTYPE *Stop)(ICoreWebView2 *This);
        HRESULT (STDMETHODCALLTYPE *add_NewWindowRequested)(ICoreWebView2 *This, ICoreWebView2NewWindowRequestedEventHandler *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_NewWindowRequested)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *add_DocumentTitleChanged)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_DocumentTitleChanged)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *get_DocumentTitle)(ICoreWebView2 *This, LPWSTR *title);
        HRESULT (STDMETHODCALLTYPE *AddHostObjectToScript)(ICoreWebView2 *This, LPCWSTR name, VARIANT *object);
        HRESULT (STDMETHODCALLTYPE *RemoveHostObjectFromScript)(ICoreWebView2 *This, LPCWSTR name);
        HRESULT (STDMETHODCALLTYPE *OpenDevToolsWindow)(ICoreWebView2 *This);
        HRESULT (STDMETHODCALLTYPE *add_ContainsFullScreenElementChanged)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_ContainsFullScreenElementChanged)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *get_ContainsFullScreenElement)(ICoreWebView2 *This, BOOL *value);
        HRESULT (STDMETHODCALLTYPE *add_WebResourceRequested)(ICoreWebView2 *This, ICoreWebView2WebResourceRequestedEventHandler *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_WebResourceRequested)(ICoreWebView2 *This, EventRegistrationToken token);
        HRESULT (STDMETHODCALLTYPE *AddWebResourceRequestedFilter)(ICoreWebView2 *This, LPCWSTR uri, COREWEBVIEW2_WEB_RESOURCE_CONTEXT resourceContext);
        HRESULT (STDMETHODCALLTYPE *RemoveWebResourceRequestedFilter)(ICoreWebView2 *This, LPCWSTR uri, COREWEBVIEW2_WEB_RESOURCE_CONTEXT resourceContext);
        HRESULT (STDMETHODCALLTYPE *add_WindowCloseRequested)(ICoreWebView2 *This, void *handler, EventRegistrationToken *token);
        HRESULT (STDMETHODCALLTYPE *remove_WindowCloseRequested)(ICoreWebView2 *This, EventRegistrationToken token);
} ICoreWebView2Vtbl;

struct ICoreWebView2
{
        const ICoreWebView2Vtbl *lpVtbl;
};


typedef struct ICoreWebView2WebResourceRequestVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2WebResourceRequest *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2WebResourceRequest *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2WebResourceRequest *This);
        HRESULT (STDMETHODCALLTYPE *get_Uri)(ICoreWebView2WebResourceRequest *This, LPWSTR *uri);
        HRESULT (STDMETHODCALLTYPE *put_Uri)(ICoreWebView2WebResourceRequest *This, LPCWSTR uri);
        HRESULT (STDMETHODCALLTYPE *get_Method)(ICoreWebView2WebResourceRequest *This, LPWSTR *method);
        HRESULT (STDMETHODCALLTYPE *put_Method)(ICoreWebView2WebResourceRequest *This, LPCWSTR method);
        HRESULT (STDMETHODCALLTYPE *get_Content)(ICoreWebView2WebResourceRequest *This, IStream **content);
        HRESULT (STDMETHODCALLTYPE *put_Content)(ICoreWebView2WebResourceRequest *This, IStream *content);
        HRESULT (STDMETHODCALLTYPE *get_Headers)(ICoreWebView2WebResourceRequest *This, void **headers);
} ICoreWebView2WebResourceRequestVtbl;

struct ICoreWebView2WebResourceRequest
{
        const ICoreWebView2WebResourceRequestVtbl *lpVtbl;
};


typedef struct ICoreWebView2WebResourceRequestedEventArgsVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2WebResourceRequestedEventArgs *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2WebResourceRequestedEventArgs *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2WebResourceRequestedEventArgs *This);
        HRESULT (STDMETHODCALLTYPE *get_Request)(ICoreWebView2WebResourceRequestedEventArgs *This, ICoreWebView2WebResourceRequest **request);
        HRESULT (STDMETHODCALLTYPE *get_Response)(ICoreWebView2WebResourceRequestedEventArgs *This, ICoreWebView2WebResourceResponse **response);
        HRESULT (STDMETHODCALLTYPE *put_Response)(ICoreWebView2WebResourceRequestedEventArgs *This, ICoreWebView2WebResourceResponse *response);
        HRESULT (STDMETHODCALLTYPE *GetDeferral)(ICoreWebView2WebResourceRequestedEventArgs *This, void **deferral);
        HRESULT (STDMETHODCALLTYPE *get_ResourceContext)(ICoreWebView2WebResourceRequestedEventArgs *This, COREWEBVIEW2_WEB_RESOURCE_CONTEXT *context);
} ICoreWebView2WebResourceRequestedEventArgsVtbl;

struct ICoreWebView2WebResourceRequestedEventArgs
{
        const ICoreWebView2WebResourceRequestedEventArgsVtbl *lpVtbl;
};


typedef struct ICoreWebView2WebMessageReceivedEventArgsVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2WebMessageReceivedEventArgs *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2WebMessageReceivedEventArgs *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2WebMessageReceivedEventArgs *This);
        HRESULT (STDMETHODCALLTYPE *get_Source)(ICoreWebView2WebMessageReceivedEventArgs *This, LPWSTR *source);
        HRESULT (STDMETHODCALLTYPE *get_WebMessageAsJson)(ICoreWebView2WebMessageReceivedEventArgs *This, LPWSTR *webMessageAsJson);
        HRESULT (STDMETHODCALLTYPE *TryGetWebMessageAsString)(ICoreWebView2WebMessageReceivedEventArgs *This, LPWSTR *webMessageAsString);
} ICoreWebView2WebMessageReceivedEventArgsVtbl;

struct ICoreWebView2WebMessageReceivedEventArgs
{
        const ICoreWebView2WebMessageReceivedEventArgsVtbl *lpVtbl;
};


typedef struct ICoreWebView2NavigationStartingEventArgsVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2NavigationStartingEventArgs *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2NavigationStartingEventArgs *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2NavigationStartingEventArgs *This);
        HRESULT (STDMETHODCALLTYPE *get_Uri)(ICoreWebView2NavigationStartingEventArgs *This, LPWSTR *uri);
        HRESULT (STDMETHODCALLTYPE *get_IsUserInitiated)(ICoreWebView2NavigationStartingEventArgs *This, BOOL *isUserInitiated);
        HRESULT (STDMETHODCALLTYPE *get_IsRedirected)(ICoreWebView2NavigationStartingEventArgs *This, BOOL *isRedirected);
        HRESULT (STDMETHODCALLTYPE *get_RequestHeaders)(ICoreWebView2NavigationStartingEventArgs *This, void **requestHeaders);
        HRESULT (STDMETHODCALLTYPE *get_Cancel)(ICoreWebView2NavigationStartingEventArgs *This, BOOL *cancel);
        HRESULT (STDMETHODCALLTYPE *put_Cancel)(ICoreWebView2NavigationStartingEventArgs *This, BOOL cancel);
        HRESULT (STDMETHODCALLTYPE *get_NavigationId)(ICoreWebView2NavigationStartingEventArgs *This, UINT64 *navigationId);
} ICoreWebView2NavigationStartingEventArgsVtbl;

struct ICoreWebView2NavigationStartingEventArgs
{
        const ICoreWebView2NavigationStartingEventArgsVtbl *lpVtbl;
};


typedef struct ICoreWebView2NewWindowRequestedEventArgsVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2NewWindowRequestedEventArgs *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2NewWindowRequestedEventArgs *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2NewWindowRequestedEventArgs *This);
        HRESULT (STDMETHODCALLTYPE *get_Uri)(ICoreWebView2NewWindowRequestedEventArgs *This, LPWSTR *uri);
        HRESULT (STDMETHODCALLTYPE *put_NewWindow)(ICoreWebView2NewWindowRequestedEventArgs *This, ICoreWebView2 *newWindow);
        HRESULT (STDMETHODCALLTYPE *get_NewWindow)(ICoreWebView2NewWindowRequestedEventArgs *This, ICoreWebView2 **newWindow);
        HRESULT (STDMETHODCALLTYPE *put_Handled)(ICoreWebView2NewWindowRequestedEventArgs *This, BOOL handled);
        HRESULT (STDMETHODCALLTYPE *get_Handled)(ICoreWebView2NewWindowRequestedEventArgs *This, BOOL *handled);
        HRESULT (STDMETHODCALLTYPE *get_IsUserInitiated)(ICoreWebView2NewWindowRequestedEventArgs *This, BOOL *isUserInitiated);
        HRESULT (STDMETHODCALLTYPE *GetDeferral)(ICoreWebView2NewWindowRequestedEventArgs *This, void **deferral);
} ICoreWebView2NewWindowRequestedEventArgsVtbl;

struct ICoreWebView2NewWindowRequestedEventArgs
{
        const ICoreWebView2NewWindowRequestedEventArgsVtbl *lpVtbl;
};


typedef struct ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This);
        HRESULT (STDMETHODCALLTYPE *Invoke)(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This, HRESULT errorCode, ICoreWebView2Environment *createdEnvironment);
} ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl;

struct ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler
{
        const ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl *lpVtbl;
};


typedef struct ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This);
        HRESULT (STDMETHODCALLTYPE *Invoke)(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This, HRESULT errorCode, ICoreWebView2Controller *createdController);
} ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl;

struct ICoreWebView2CreateCoreWebView2ControllerCompletedHandler
{
        const ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl *lpVtbl;
};


typedef struct ICoreWebView2WebResourceRequestedEventHandlerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2WebResourceRequestedEventHandler *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2WebResourceRequestedEventHandler *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2WebResourceRequestedEventHandler *This);
        HRESULT (STDMETHODCALLTYPE *Invoke)(ICoreWebView2WebResourceRequestedEventHandler *This, ICoreWebView2 *sender, ICoreWebView2WebResourceRequestedEventArgs *args);
} ICoreWebView2WebResourceRequestedEventHandlerVtbl;

struct ICoreWebView2WebResourceRequestedEventHandler
{
        const ICoreWebView2WebResourceRequestedEventHandlerVtbl *lpVtbl;
};


typedef struct ICoreWebView2WebMessageReceivedEventHandlerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2WebMessageReceivedEventHandler *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2WebMessageReceivedEventHandler *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2WebMessageReceivedEventHandler *This);
        HRESULT (STDMETHODCALLTYPE *Invoke)(ICoreWebView2WebMessageReceivedEventHandler *This, ICoreWebView2 *sender, ICoreWebView2WebMessageReceivedEventArgs *args);
} ICoreWebView2WebMessageReceivedEventHandlerVtbl;

struct ICoreWebView2WebMessageReceivedEventHandler
{
        const ICoreWebView2WebMessageReceivedEventHandlerVtbl *lpVtbl;
};


typedef struct ICoreWebView2NavigationStartingEventHandlerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2NavigationStartingEventHandler *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2NavigationStartingEventHandler *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2NavigationStartingEventHandler *This);
        HRESULT (STDMETHODCALLTYPE *Invoke)(ICoreWebView2NavigationStartingEventHandler *This, ICoreWebView2 *sender, ICoreWebView2NavigationStartingEventArgs *args);
} ICoreWebView2NavigationStartingEventHandlerVtbl;

struct ICoreWebView2NavigationStartingEventHandler
{
        const ICoreWebView2NavigationStartingEventHandlerVtbl *lpVtbl;
};


typedef struct ICoreWebView2NavigationCompletedEventHandlerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2NavigationCompletedEventHandler *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2NavigationCompletedEventHandler *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2NavigationCompletedEventHandler *This);
        HRESULT (STDMETHODCALLTYPE *Invoke)(ICoreWebView2NavigationCompletedEventHandler *This, ICoreWebView2 *sender, ICoreWebView2NavigationCompletedEventArgs *args);
} ICoreWebView2NavigationCompletedEventHandlerVtbl;

struct ICoreWebView2NavigationCompletedEventHandler
{
        const ICoreWebView2NavigationCompletedEventHandlerVtbl *lpVtbl;
};


typedef struct ICoreWebView2NewWindowRequestedEventHandlerVtbl
{
        HRESULT (STDMETHODCALLTYPE *QueryInterface)(ICoreWebView2NewWindowRequestedEventHandler *This, REFIID riid, void **ppvObject);
        ULONG (STDMETHODCALLTYPE *AddRef)(ICoreWebView2NewWindowRequestedEventHandler *This);
        ULONG (STDMETHODCALLTYPE *Release)(ICoreWebView2NewWindowRequestedEventHandler *This);
        HRESULT (STDMETHODCALLTYPE *Invoke)(ICoreWebView2NewWindowRequestedEventHandler *This, ICoreWebView2 *sender, ICoreWebView2NewWindowRequestedEventArgs *args);
} ICoreWebView2NewWindowRequestedEventHandlerVtbl;

struct ICoreWebView2NewWindowRequestedEventHandler
{
        const ICoreWebView2NewWindowRequestedEventHandlerVtbl *lpVtbl;
};


typedef HRESULT (STDMETHODCALLTYPE *CreateCoreWebView2EnvironmentWithOptions_fn)(
        LPCWSTR browserExecutableFolder,
        LPCWSTR userDataFolder,
        void *environmentOptions,
        ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *environmentCreatedHandler
);

typedef HRESULT (STDMETHODCALLTYPE *CreateWebViewEnvironmentWithOptionsInternal_fn)(
        bool checkRunningInstance,
        int runtimeType,
        PCWSTR unknown,
        IUnknown *environmentOptions,
        ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *environmentCreatedHandler
);




/* ============================================================================
 * Constants & Internal State
 * ============================================================================ */

#define WM_JENVIEW_DISPATCH (WM_APP + 1)

static const wchar_t *WINDOW_CLASS_NAME = L"JenviewWindowClass";
static const char *VIRTUAL_ORIGIN = "https://app.jenview.localhost";
static const wchar_t *VIRTUAL_FILTER_W = L"https://app.jenview.localhost/*";

static const wchar_t *BRIDGE_INIT_SCRIPT_W =
        L"(function() {"
        L"    var next_id = 1;"
        L"    var pending = Object.create(null);"
        L"    window.jenview_send = function(msg) {"
        L"        window.chrome.webview.postMessage(String(msg));"
        L"    };"
        L"    window.jenview_call = function(name, arg) {"
        L"        var payload = (arg === undefined || arg === null) ? '' : String(arg);"
        L"        window.jenview_send(String(name) + '\\n' + payload);"
        L"    };"
        L"    window.jenview_invoke = function(name, arg) {"
        L"        var fn_name = (name === undefined || name === null) ? '' : String(name);"
        L"        if (!fn_name || fn_name.indexOf('\\n') !== -1 || fn_name.indexOf('\\r') !== -1) {"
        L"            return Promise.reject(new Error('Invalid invoke handler name'));"
        L"        }"
        L"        var payload = (arg === undefined || arg === null) ? '' : String(arg);"
        L"        var id = String(next_id++);"
        L"        return new Promise(function(resolve, reject) {"
        L"            pending[id] = { resolve: resolve, reject: reject };"
        L"            window.jenview_send('\\r' + id + '\\n' + fn_name + '\\n' + payload);"
        L"        });"
        L"    };"
        L"    window.__jenview_reply = function(id, ok, payload) {"
        L"        var entry = pending[id];"
        L"        if (!entry) return;"
        L"        delete pending[id];"
        L"        if (ok) {"
        L"            entry.resolve(payload);"
        L"        } else {"
        L"            entry.reject(new Error(payload));"
        L"        }"
        L"    };"
        L"})();";


typedef struct jenview_dispatch_gate
{
        CRITICAL_SECTION lock;
        int refcount;
        bool alive;
} jenview_dispatch_gate;


typedef struct jenview_dispatch_task
{
        jenview_dispatch_gate *gate;
        jenview_os_dispatch_fn fn;
        void *user_data;
} jenview_dispatch_task;


typedef struct jenview_com_handler
{
        const void *lpVtbl;
        jenview_os_state *os;
} jenview_com_handler;


struct jenview_os_state
{
        HWND hwnd;
        HICON hicon;
        HMODULE wv2_module;
        ICoreWebView2Environment *env;
        ICoreWebView2Controller *controller;
        ICoreWebView2 *webview;
        jenview_dispatch_gate *dispatch_gate;
        jenview_com_handler env_handler;
        jenview_com_handler ctrl_handler;
        jenview_com_handler resource_handler;
        jenview_com_handler message_handler;
        jenview_com_handler nav_start_handler;
        jenview_com_handler nav_done_handler;
        jenview_com_handler new_window_handler;
        jenview_os_asset_fn asset_cb;
        jenview_os_message_fn message_cb;
        jenview_os_ready_fn ready_cb;
        jenview_os_close_fn close_cb;
        void *user_data;
        char *uri_scheme;
        int min_width;
        int min_height;
        int max_width;
        int max_height;
        bool external_links;
        bool is_fullscreen;
        bool is_running;
        bool init_done;
        bool init_failed;
        bool com_initialized;
        bool internal_navigating;
        DWORD saved_style;
        WINDOWPLACEMENT saved_placement;
};




/* ============================================================================
 * UTF-8 / UTF-16 & URL Helpers
 * ============================================================================ */

static wchar_t *utf8_to_wide(const char *utf8)
{
        if (!utf8)
        {
                return NULL;
        }

        int needed = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
        if (needed <= 0)
        {
                return NULL;
        }

        wchar_t *wide = (wchar_t *)jenview_sys_malloc((size_t)needed * sizeof(wchar_t));
        if (!wide)
        {
                return NULL;
        }

        if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wide, needed) <= 0)
        {
                jenview_sys_free(wide);
                return NULL;
        }

        return wide;
}


static char *wide_to_utf8(const wchar_t *wide)
{
        if (!wide)
        {
                return NULL;
        }

        int needed = WideCharToMultiByte(CP_UTF8, 0, wide, -1, NULL, 0, NULL, NULL);
        if (needed <= 0)
        {
                return NULL;
        }

        char *utf8 = (char *)jenview_sys_malloc((size_t)needed);
        if (!utf8)
        {
                return NULL;
        }

        if (WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8, needed, NULL, NULL) <= 0)
        {
                jenview_sys_free(utf8);
                return NULL;
        }

        return utf8;
}


static bool starts_with_icase(const char *str, const char *prefix)
{
        while (*prefix != '\0')
        {
                if (*str == '\0' || jenview_sys_tolower(*str) != jenview_sys_tolower(*prefix))
                {
                        return false;
                }
                str++;
                prefix++;
        }
        return true;
}


static bool uri_has_external_scheme(const char *uri)
{
        if (!uri)
        {
                return false;
        }

        return starts_with_icase(uri, "http://") ||
                starts_with_icase(uri, "https://") ||
                starts_with_icase(uri, "mailto:");
}


static bool is_virtual_app_uri(const char *uri)
{
        if (!uri)
        {
                return false;
        }

        size_t len = jenview_sys_strlen(VIRTUAL_ORIGIN);
        if (!starts_with_icase(uri, VIRTUAL_ORIGIN))
        {
                return false;
        }

        return uri[len] == '\0' || uri[len] == '/' || uri[len] == '?' || uri[len] == '#';
}


static char *map_app_url_to_virtual(const jenview_os_state *os, const char *url)
{
        if (!os || !os->uri_scheme || !url)
        {
                return jenview_sys_strdup(url);
        }

        size_t scheme_len = jenview_sys_strlen(os->uri_scheme);
        if (jenview_sys_strncmp(url, os->uri_scheme, scheme_len) != 0 ||
                jenview_sys_strncmp(url + scheme_len, "://localhost", 12) != 0)
        {
                return jenview_sys_strdup(url);
        }

        const char *rest = url + scheme_len + 12;
        size_t origin_len = jenview_sys_strlen(VIRTUAL_ORIGIN);
        size_t rest_len = jenview_sys_strlen(rest);

        char *mapped = (char *)jenview_sys_malloc(origin_len + rest_len + 1);
        if (!mapped)
        {
                return NULL;
        }

        jenview_sys_memcpy(mapped, VIRTUAL_ORIGIN, origin_len);
        jenview_sys_memcpy(mapped + origin_len, rest, rest_len + 1);
        return mapped;
}


static char *map_virtual_url_to_app(const jenview_os_state *os, const char *url)
{
        if (!os || !os->uri_scheme || !is_virtual_app_uri(url))
        {
                return jenview_sys_strdup(url);
        }

        const char *rest = url + jenview_sys_strlen(VIRTUAL_ORIGIN);
        size_t scheme_len = jenview_sys_strlen(os->uri_scheme);
        size_t rest_len = jenview_sys_strlen(rest);

        char *mapped = (char *)jenview_sys_malloc(scheme_len + 12 + rest_len + 1);
        if (!mapped)
        {
                return NULL;
        }

        jenview_sys_memcpy(mapped, os->uri_scheme, scheme_len);
        jenview_sys_memcpy(mapped + scheme_len, "://localhost", 12);
        jenview_sys_memcpy(mapped + scheme_len + 12, rest, rest_len + 1);
        return mapped;
}




/* ============================================================================
 * Thread-Safe Dispatch Gate
 * ============================================================================ */

static void dispatch_gate_close(jenview_dispatch_gate *gate)
{
        if (!gate)
        {
                return;
        }

        EnterCriticalSection(&gate->lock);
        gate->alive = false;
        LeaveCriticalSection(&gate->lock);
}


static void dispatch_gate_unref(jenview_dispatch_gate *gate)
{
        if (!gate)
        {
                return;
        }

        bool should_free = false;

        EnterCriticalSection(&gate->lock);
        gate->refcount--;
        should_free = (gate->refcount == 0);
        LeaveCriticalSection(&gate->lock);

        if (should_free)
        {
                DeleteCriticalSection(&gate->lock);
                jenview_sys_free(gate);
        }
}


static void run_dispatch_task(jenview_dispatch_task *task)
{
        if (!task)
        {
                return;
        }

        bool should_run = false;

        EnterCriticalSection(&task->gate->lock);
        should_run = task->gate->alive;
        LeaveCriticalSection(&task->gate->lock);

        if (should_run && task->fn)
        {
                task->fn(task->user_data);
        }

        dispatch_gate_unref(task->gate);
        jenview_sys_free(task);
}




/* ============================================================================
 * WebView2 COM Callback Handlers
 * ============================================================================ */

static HRESULT STDMETHODCALLTYPE com_handler_qi(void *This, REFIID riid, void **ppvObject)
{
        (void)riid;
        if (!ppvObject)
        {
                return E_POINTER;
        }
        *ppvObject = This;
        return S_OK;
}


static ULONG STDMETHODCALLTYPE com_handler_addref(void *This)
{
        (void)This;
        return 1;
}


static ULONG STDMETHODCALLTYPE com_handler_release(void *This)
{
        (void)This;
        return 1;
}


static HRESULT STDMETHODCALLTYPE on_web_resource_requested(
        ICoreWebView2WebResourceRequestedEventHandler *This,
        ICoreWebView2 *sender,
        ICoreWebView2WebResourceRequestedEventArgs *args
)
{
        (void)sender;
        jenview_os_state *os = ((jenview_com_handler *)This)->os;
        if (!os || !os->env || !os->asset_cb || !args)
        {
                return S_OK;
        }

        ICoreWebView2WebResourceRequest *request = NULL;
        if (FAILED(args->lpVtbl->get_Request(args, &request)) || !request)
        {
                return S_OK;
        }

        LPWSTR wuri = NULL;
        if (FAILED(request->lpVtbl->get_Uri(request, &wuri)) || !wuri)
        {
                request->lpVtbl->Release(request);
                return S_OK;
        }

        char *uri_utf8 = wide_to_utf8(wuri);
        CoTaskMemFree(wuri);
        request->lpVtbl->Release(request);

        if (!uri_utf8)
        {
                return S_OK;
        }

        char *app_uri = map_virtual_url_to_app(os, uri_utf8);
        jenview_sys_free(uri_utf8);

        if (!app_uri)
        {
                return S_OK;
        }

        jenview_os_asset asset = { 0 };
        ICoreWebView2WebResourceResponse *response = NULL;

        if (os->asset_cb(app_uri, &asset, os->user_data))
        {
                IStream *stream = SHCreateMemStream(
                        (const BYTE *)asset.data,
                        (UINT)asset.size
                );

                char headers_utf8[256];
                snprintf(
                        headers_utf8,
                        sizeof(headers_utf8),
                        "Content-Type: %s\r\nAccess-Control-Allow-Origin: *",
                        asset.mime_type ? asset.mime_type : "application/octet-stream"
                );

                wchar_t *wheaders = utf8_to_wide(headers_utf8);

                os->env->lpVtbl->CreateWebResourceResponse(
                        os->env,
                        stream,
                        200,
                        L"OK",
                        wheaders ? wheaders : L"Content-Type: application/octet-stream",
                        &response
                );

                jenview_sys_free(wheaders);
                if (stream)
                {
                        IStream_Release(stream);
                }
        }
        else
        {
                os->env->lpVtbl->CreateWebResourceResponse(
                        os->env,
                        NULL,
                        404,
                        L"Not Found",
                        L"Content-Type: text/plain",
                        &response
                );
        }

        if (response)
        {
                args->lpVtbl->put_Response(args, response);
                ((IUnknown *)response)->lpVtbl->Release((IUnknown *)response);
        }

        jenview_sys_free(app_uri);
        return S_OK;
}


static HRESULT STDMETHODCALLTYPE on_web_message_received(
        ICoreWebView2WebMessageReceivedEventHandler *This,
        ICoreWebView2 *sender,
        ICoreWebView2WebMessageReceivedEventArgs *args
)
{
        (void)sender;
        jenview_os_state *os = ((jenview_com_handler *)This)->os;
        if (!os || !os->message_cb || !args)
        {
                return S_OK;
        }

        LPWSTR wmsg = NULL;
        if (SUCCEEDED(args->lpVtbl->TryGetWebMessageAsString(args, &wmsg)) && wmsg)
        {
                char *msg = wide_to_utf8(wmsg);
                CoTaskMemFree(wmsg);

                if (msg)
                {
                        os->message_cb(msg, os->user_data);
                        jenview_sys_free(msg);
                }
        }

        return S_OK;
}


static HRESULT STDMETHODCALLTYPE on_navigation_starting(
        ICoreWebView2NavigationStartingEventHandler *This,
        ICoreWebView2 *sender,
        ICoreWebView2NavigationStartingEventArgs *args
)
{
        (void)sender;
        jenview_os_state *os = ((jenview_com_handler *)This)->os;
        if (!os || !os->external_links || os->internal_navigating || !args)
        {
                return S_OK;
        }

        BOOL user_initiated = FALSE;
        args->lpVtbl->get_IsUserInitiated(args, &user_initiated);
        if (!user_initiated)
        {
                return S_OK;
        }

        LPWSTR wuri = NULL;
        if (SUCCEEDED(args->lpVtbl->get_Uri(args, &wuri)) && wuri)
        {
                char *uri = wide_to_utf8(wuri);
                CoTaskMemFree(wuri);

                if (uri)
                {
                        if (uri_has_external_scheme(uri) && !is_virtual_app_uri(uri))
                        {
                                args->lpVtbl->put_Cancel(args, TRUE);
                                jenview_os_open_url(os, uri);
                        }
                        jenview_sys_free(uri);
                }
        }

        return S_OK;
}


static HRESULT STDMETHODCALLTYPE on_navigation_completed(
        ICoreWebView2NavigationCompletedEventHandler *This,
        ICoreWebView2 *sender,
        ICoreWebView2NavigationCompletedEventArgs *args
)
{
        (void)sender;
        (void)args;
        jenview_os_state *os = ((jenview_com_handler *)This)->os;

        if (os)
        {
                os->internal_navigating = false;
                if (os->ready_cb)
                {
                        os->ready_cb(os->user_data);
                }
        }

        return S_OK;
}


static HRESULT STDMETHODCALLTYPE on_new_window_requested(
        ICoreWebView2NewWindowRequestedEventHandler *This,
        ICoreWebView2 *sender,
        ICoreWebView2NewWindowRequestedEventArgs *args
)
{
        (void)sender;
        jenview_os_state *os = ((jenview_com_handler *)This)->os;
        if (!os || !os->external_links || !args)
        {
                return S_OK;
        }

        LPWSTR wuri = NULL;
        if (SUCCEEDED(args->lpVtbl->get_Uri(args, &wuri)) && wuri)
        {
                char *uri = wide_to_utf8(wuri);
                CoTaskMemFree(wuri);

                if (uri)
                {
                        if (uri_has_external_scheme(uri) && !is_virtual_app_uri(uri))
                        {
                                args->lpVtbl->put_Handled(args, TRUE);
                                jenview_os_open_url(os, uri);
                        }
                        jenview_sys_free(uri);
                }
        }

        return S_OK;
}


static const ICoreWebView2WebResourceRequestedEventHandlerVtbl RESOURCE_HANDLER_VTBL =
{
        (HRESULT (STDMETHODCALLTYPE *)(ICoreWebView2WebResourceRequestedEventHandler *, REFIID, void **))com_handler_qi,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2WebResourceRequestedEventHandler *))com_handler_addref,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2WebResourceRequestedEventHandler *))com_handler_release,
        on_web_resource_requested
};

static const ICoreWebView2WebMessageReceivedEventHandlerVtbl MESSAGE_HANDLER_VTBL =
{
        (HRESULT (STDMETHODCALLTYPE *)(ICoreWebView2WebMessageReceivedEventHandler *, REFIID, void **))com_handler_qi,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2WebMessageReceivedEventHandler *))com_handler_addref,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2WebMessageReceivedEventHandler *))com_handler_release,
        on_web_message_received
};

static const ICoreWebView2NavigationStartingEventHandlerVtbl NAV_START_HANDLER_VTBL =
{
        (HRESULT (STDMETHODCALLTYPE *)(ICoreWebView2NavigationStartingEventHandler *, REFIID, void **))com_handler_qi,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2NavigationStartingEventHandler *))com_handler_addref,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2NavigationStartingEventHandler *))com_handler_release,
        on_navigation_starting
};

static const ICoreWebView2NavigationCompletedEventHandlerVtbl NAV_DONE_HANDLER_VTBL =
{
        (HRESULT (STDMETHODCALLTYPE *)(ICoreWebView2NavigationCompletedEventHandler *, REFIID, void **))com_handler_qi,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2NavigationCompletedEventHandler *))com_handler_addref,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2NavigationCompletedEventHandler *))com_handler_release,
        on_navigation_completed
};

static const ICoreWebView2NewWindowRequestedEventHandlerVtbl NEW_WINDOW_HANDLER_VTBL =
{
        (HRESULT (STDMETHODCALLTYPE *)(ICoreWebView2NewWindowRequestedEventHandler *, REFIID, void **))com_handler_qi,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2NewWindowRequestedEventHandler *))com_handler_addref,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2NewWindowRequestedEventHandler *))com_handler_release,
        on_new_window_requested
};


static void resize_webview_to_client(jenview_os_state *os)
{
        if (!os || !os->hwnd || !os->controller)
        {
                return;
        }

        RECT bounds = { 0 };
        GetClientRect(os->hwnd, &bounds);
        os->controller->lpVtbl->put_Bounds(os->controller, bounds);
}


static HRESULT STDMETHODCALLTYPE on_controller_created(
        ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *This,
        HRESULT errorCode,
        ICoreWebView2Controller *controller
)
{
        jenview_os_state *os = ((jenview_com_handler *)This)->os;
        if (!os)
        {
                return S_OK;
        }

        if (FAILED(errorCode) || !controller)
        {
                os->init_failed = true;
                os->init_done = true;
                return S_OK;
        }

        controller->lpVtbl->AddRef(controller);
        os->controller = controller;

        ICoreWebView2 *webview = NULL;
        if (FAILED(controller->lpVtbl->get_CoreWebView2(controller, &webview)) || !webview)
        {
                os->init_failed = true;
                os->init_done = true;
                return S_OK;
        }

        os->webview = webview;

        ICoreWebView2Settings *settings = NULL;
        if (SUCCEEDED(webview->lpVtbl->get_Settings(webview, &settings)) && settings)
        {
                settings->lpVtbl->put_IsScriptEnabled(settings, TRUE);
                settings->lpVtbl->put_IsWebMessageEnabled(settings, TRUE);
                settings->lpVtbl->put_AreDevToolsEnabled(settings, FALSE);
                settings->lpVtbl->Release(settings);
        }

        webview->lpVtbl->AddScriptToExecuteOnDocumentCreated(webview, BRIDGE_INIT_SCRIPT_W, NULL);

        EventRegistrationToken token = { 0 };
        webview->lpVtbl->add_WebMessageReceived(
                webview,
                (ICoreWebView2WebMessageReceivedEventHandler *)&os->message_handler,
                &token
        );

        webview->lpVtbl->add_NavigationStarting(
                webview,
                (ICoreWebView2NavigationStartingEventHandler *)&os->nav_start_handler,
                &token
        );

        webview->lpVtbl->add_NavigationCompleted(
                webview,
                (ICoreWebView2NavigationCompletedEventHandler *)&os->nav_done_handler,
                &token
        );

        webview->lpVtbl->add_NewWindowRequested(
                webview,
                (ICoreWebView2NewWindowRequestedEventHandler *)&os->new_window_handler,
                &token
        );

        if (os->asset_cb)
        {
                webview->lpVtbl->AddWebResourceRequestedFilter(
                        webview,
                        VIRTUAL_FILTER_W,
                        COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL
                );

                webview->lpVtbl->add_WebResourceRequested(
                        webview,
                        (ICoreWebView2WebResourceRequestedEventHandler *)&os->resource_handler,
                        &token
                );
        }

        resize_webview_to_client(os);
        controller->lpVtbl->put_IsVisible(controller, TRUE);

        os->init_done = true;
        return S_OK;
}


static const ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl CTRL_HANDLER_VTBL =
{
        (HRESULT (STDMETHODCALLTYPE *)(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *, REFIID, void **))com_handler_qi,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *))com_handler_addref,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *))com_handler_release,
        on_controller_created
};


static HRESULT STDMETHODCALLTYPE on_environment_created(
        ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *This,
        HRESULT errorCode,
        ICoreWebView2Environment *env
)
{
        jenview_os_state *os = ((jenview_com_handler *)This)->os;
        if (!os)
        {
                return S_OK;
        }

        if (FAILED(errorCode) || !env)
        {
                os->init_failed = true;
                os->init_done = true;
                return S_OK;
        }

        env->lpVtbl->AddRef(env);
        os->env = env;

        HRESULT hr = env->lpVtbl->CreateCoreWebView2Controller(
                env,
                os->hwnd,
                (ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *)&os->ctrl_handler
        );

        if (FAILED(hr))
        {
                os->init_failed = true;
                os->init_done = true;
        }

        return S_OK;
}


static const ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl ENV_HANDLER_VTBL =
{
        (HRESULT (STDMETHODCALLTYPE *)(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *, REFIID, void **))com_handler_qi,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *))com_handler_addref,
        (ULONG (STDMETHODCALLTYPE *)(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *))com_handler_release,
        on_environment_created
};




/* ============================================================================
 * WebView2 Runtime Discovery (WebView2Loader.dll or Installed Edge Runtime)
 * ============================================================================ */

static HMODULE load_embedded_webview2_from_registry(void)
{
        static const HKEY ROOTS[] = { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };
        static const wchar_t *SUBKEYS[] =
        {
                L"SOFTWARE\\WOW6432Node\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}",
                L"SOFTWARE\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}"
        };

#if defined(_M_ARM64) || defined(__aarch64__)
        static const wchar_t *ARCH_DIR = L"arm64";
#elif defined(_M_X64) || defined(__x86_64__)
        static const wchar_t *ARCH_DIR = L"x64";
#else
        static const wchar_t *ARCH_DIR = L"x86";
#endif

        for (size_t r = 0; r < sizeof(ROOTS) / sizeof(ROOTS[0]); r++)
        {
                for (size_t k = 0; k < sizeof(SUBKEYS) / sizeof(SUBKEYS[0]); k++)
                {
                        HKEY hkey = NULL;
                        if (RegOpenKeyExW(ROOTS[r], SUBKEYS[k], 0, KEY_READ, &hkey) != ERROR_SUCCESS)
                        {
                                continue;
                        }

                        wchar_t location[MAX_PATH] = { 0 };
                        DWORD size = sizeof(location);
                        DWORD type = 0;
                        LONG res = RegQueryValueExW(hkey, L"ebwebview", NULL, &type, (LPBYTE)location, &size);

                        if (res == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && location[0] != L'\0')
                        {
                                RegCloseKey(hkey);
                                wchar_t dll_path[MAX_PATH * 2];
                                _snwprintf(
                                        dll_path,
                                        sizeof(dll_path) / sizeof(dll_path[0]),
                                        L"%ls\\EBWebView\\%ls\\EmbeddedBrowserWebView.dll",
                                        location,
                                        ARCH_DIR
                                );
                                dll_path[(sizeof(dll_path) / sizeof(dll_path[0])) - 1] = L'\0';

                                HMODULE mod = LoadLibraryW(dll_path);
                                if (mod)
                                {
                                        return mod;
                                }
                                continue;
                        }

                        wchar_t version[MAX_PATH] = { 0 };
                        size = sizeof(version);
                        res = RegQueryValueExW(hkey, L"pv", NULL, &type, (LPBYTE)version, &size);
                        RegCloseKey(hkey);

                        if (res == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && version[0] != L'\0')
                        {
                                wchar_t base_dir[MAX_PATH] = { 0 };
                                const wchar_t *env_var = (ROOTS[r] == HKEY_LOCAL_MACHINE)
                                        ? L"ProgramFiles(x86)"
                                        : L"LOCALAPPDATA";

                                DWORD env_len = GetEnvironmentVariableW(env_var, base_dir, MAX_PATH);
                                if (env_len == 0 && ROOTS[r] == HKEY_LOCAL_MACHINE)
                                {
                                        env_len = GetEnvironmentVariableW(L"ProgramFiles", base_dir, MAX_PATH);
                                }

                                if (env_len > 0 && env_len < MAX_PATH)
                                {
                                        wchar_t dll_path[MAX_PATH * 2];
                                        _snwprintf(
                                                dll_path,
                                                sizeof(dll_path) / sizeof(dll_path[0]),
                                                L"%ls\\Microsoft\\EdgeWebView\\Application\\%ls\\EBWebView\\%ls\\EmbeddedBrowserWebView.dll",
                                                base_dir,
                                                version,
                                                ARCH_DIR
                                        );
                                        dll_path[(sizeof(dll_path) / sizeof(dll_path[0])) - 1] = L'\0';

                                        HMODULE mod = LoadLibraryW(dll_path);
                                        if (mod)
                                        {
                                                return mod;
                                        }
                                }
                        }
                }
        }

        return NULL;
}


static bool init_webview2(jenview_os_state *os)
{
        wchar_t temp_dir[MAX_PATH] = { 0 };
        wchar_t user_data[MAX_PATH * 2] = { 0 };

        if (GetTempPathW(MAX_PATH, temp_dir) > 0)
        {
                _snwprintf(
                        user_data,
                        sizeof(user_data) / sizeof(user_data[0]),
                        L"%lsjenview-webview2",
                        temp_dir
                );
                user_data[(sizeof(user_data) / sizeof(user_data[0])) - 1] = L'\0';
        }

        HRESULT hr = E_FAIL;

        os->wv2_module = LoadLibraryW(L"WebView2Loader.dll");
        if (os->wv2_module)
        {
                CreateCoreWebView2EnvironmentWithOptions_fn create_env =
                        (CreateCoreWebView2EnvironmentWithOptions_fn)(void *)GetProcAddress(
                                os->wv2_module,
                                "CreateCoreWebView2EnvironmentWithOptions"
                        );
                if (create_env)
                {
                        hr = create_env(
                                NULL,
                                user_data[0] ? user_data : NULL,
                                NULL,
                                (ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *)&os->env_handler
                        );
                }
        }

        if (FAILED(hr))
        {
                if (os->wv2_module)
                {
                        FreeLibrary(os->wv2_module);
                        os->wv2_module = NULL;
                }

                os->wv2_module = load_embedded_webview2_from_registry();
                if (!os->wv2_module)
                {
                        jenview_sys_set_error("Microsoft Edge WebView2 Runtime not found");
                        return false;
                }

                CreateWebViewEnvironmentWithOptionsInternal_fn create_internal =
                        (CreateWebViewEnvironmentWithOptionsInternal_fn)(void *)GetProcAddress(
                                os->wv2_module,
                                "CreateWebViewEnvironmentWithOptionsInternal"
                        );
                if (!create_internal)
                {
                        jenview_sys_set_error("failed to locate WebView2 entry point");
                        return false;
                }

                hr = create_internal(
                        true,
                        0,
                        user_data[0] ? user_data : NULL,
                        NULL,
                        (ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *)&os->env_handler
                );
        }

        if (FAILED(hr))
        {
                jenview_sys_set_error("failed to initialize WebView2 environment");
                return false;
        }

        MSG msg;
        while (!os->init_done && GetMessageW(&msg, NULL, 0, 0) > 0)
        {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
        }

        if (os->init_failed || !os->webview)
        {
                jenview_sys_set_error("failed to create WebView2 controller");
                return false;
        }

        return true;
}




/* ============================================================================
 * Win32 Window Procedure
 * ============================================================================ */

static LRESULT CALLBACK jenview_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
        jenview_os_state *os = (jenview_os_state *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

        switch (msg)
        {
                case WM_NCCREATE:
                {
                        CREATESTRUCTW *cs = (CREATESTRUCTW *)lparam;
                        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
                        return DefWindowProcW(hwnd, msg, wparam, lparam);
                }

                case WM_SIZE:
                        if (os)
                        {
                                resize_webview_to_client(os);
                        }
                        return 0;

                case WM_MOVE:
                case WM_MOVING:
                        if (os && os->controller)
                        {
                                os->controller->lpVtbl->NotifyParentWindowPositionChanged(os->controller);
                        }
                        return DefWindowProcW(hwnd, msg, wparam, lparam);

                case WM_GETMINMAXINFO:
                        if (os)
                        {
                                MINMAXINFO *mmi = (MINMAXINFO *)lparam;
                                DWORD style = (DWORD)GetWindowLongW(hwnd, GWL_STYLE);
                                DWORD ex_style = (DWORD)GetWindowLongW(hwnd, GWL_EXSTYLE);

                                if (os->min_width > 0 && os->min_height > 0)
                                {
                                        RECT r = { 0, 0, os->min_width, os->min_height };
                                        AdjustWindowRectEx(&r, style, FALSE, ex_style);
                                        mmi->ptMinTrackSize.x = r.right - r.left;
                                        mmi->ptMinTrackSize.y = r.bottom - r.top;
                                }

                                if (os->max_width > 0 && os->max_height > 0)
                                {
                                        int mw = (os->min_width > 0 && os->max_width < os->min_width)
                                                ? os->min_width : os->max_width;
                                        int mh = (os->min_height > 0 && os->max_height < os->min_height)
                                                ? os->min_height : os->max_height;
                                        RECT r = { 0, 0, mw, mh };
                                        AdjustWindowRectEx(&r, style, FALSE, ex_style);
                                        mmi->ptMaxTrackSize.x = r.right - r.left;
                                        mmi->ptMaxTrackSize.y = r.bottom - r.top;
                                }
                                return 0;
                        }
                        break;

                case WM_JENVIEW_DISPATCH:
                        run_dispatch_task((jenview_dispatch_task *)lparam);
                        return 0;

                case WM_CLOSE:
                        if (os && os->close_cb)
                        {
                                if (!os->close_cb(os->user_data))
                                {
                                        return 0;
                                }
                        }
                        DestroyWindow(hwnd);
                        return 0;

                case WM_DESTROY:
                        if (os)
                        {
                                dispatch_gate_close(os->dispatch_gate);
                                os->hwnd = NULL;
                                if (os->is_running)
                                {
                                        os->is_running = false;
                                        PostQuitMessage(0);
                                }
                        }
                        return 0;

                default:
                        break;
        }

        return DefWindowProcW(hwnd, msg, wparam, lparam);
}




/* ============================================================================
 * Public OS Binding Implementation
 * ============================================================================ */

jenview_os_state *jenview_os_create(const jenview_os_config *config)
{
        if (!config)
        {
                jenview_sys_set_error("invalid OS configuration");
                return NULL;
        }

        jenview_os_state *os = (jenview_os_state *)jenview_sys_calloc(1, sizeof(jenview_os_state));
        if (!os)
        {
                jenview_sys_set_error("out of memory");
                return NULL;
        }

        HRESULT com_hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        if (SUCCEEDED(com_hr))
        {
                os->com_initialized = true;
        }
        else if (com_hr != RPC_E_CHANGED_MODE)
        {
                jenview_sys_set_error("failed to initialize COM");
                jenview_sys_free(os);
                return NULL;
        }

        os->asset_cb = config->asset_cb;
        os->message_cb = config->message_cb;
        os->ready_cb = config->ready_cb;
        os->close_cb = config->close_cb;
        os->user_data = config->user_data;
        os->uri_scheme = config->uri_scheme ? jenview_sys_strdup(config->uri_scheme) : NULL;

        os->env_handler.lpVtbl = &ENV_HANDLER_VTBL;
        os->env_handler.os = os;
        os->ctrl_handler.lpVtbl = &CTRL_HANDLER_VTBL;
        os->ctrl_handler.os = os;
        os->resource_handler.lpVtbl = &RESOURCE_HANDLER_VTBL;
        os->resource_handler.os = os;
        os->message_handler.lpVtbl = &MESSAGE_HANDLER_VTBL;
        os->message_handler.os = os;
        os->nav_start_handler.lpVtbl = &NAV_START_HANDLER_VTBL;
        os->nav_start_handler.os = os;
        os->nav_done_handler.lpVtbl = &NAV_DONE_HANDLER_VTBL;
        os->nav_done_handler.os = os;
        os->new_window_handler.lpVtbl = &NEW_WINDOW_HANDLER_VTBL;
        os->new_window_handler.os = os;

        os->dispatch_gate = (jenview_dispatch_gate *)jenview_sys_calloc(1, sizeof(jenview_dispatch_gate));
        if (!os->dispatch_gate)
        {
                jenview_sys_set_error("out of memory");
                jenview_os_destroy(os);
                return NULL;
        }

        InitializeCriticalSection(&os->dispatch_gate->lock);
        os->dispatch_gate->refcount = 1;
        os->dispatch_gate->alive = true;

        HINSTANCE hinst = GetModuleHandleW(NULL);

        WNDCLASSEXW wc = { 0 };
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = jenview_wndproc;
        wc.hInstance = hinst;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = WINDOW_CLASS_NAME;
        RegisterClassExW(&wc);

        DWORD style = WS_OVERLAPPEDWINDOW;
        RECT rect = { 0, 0, config->width, config->height };
        AdjustWindowRectEx(&rect, style, FALSE, 0);

        wchar_t *wtitle = utf8_to_wide(config->title ? config->title : "jenview");

        os->hwnd = CreateWindowExW(
                0,
                WINDOW_CLASS_NAME,
                wtitle ? wtitle : L"jenview",
                style,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                rect.right - rect.left,
                rect.bottom - rect.top,
                NULL,
                NULL,
                hinst,
                os
        );

        jenview_sys_free(wtitle);

        if (!os->hwnd)
        {
                jenview_sys_set_error("failed to create Win32 window");
                jenview_os_destroy(os);
                return NULL;
        }

        if (!init_webview2(os))
        {
                jenview_os_destroy(os);
                return NULL;
        }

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
                PostQuitMessage(0);
        }

        if (os->controller)
        {
                os->controller->lpVtbl->Close(os->controller);
                os->controller->lpVtbl->Release(os->controller);
                os->controller = NULL;
        }

        if (os->webview)
        {
                os->webview->lpVtbl->Release(os->webview);
                os->webview = NULL;
        }

        if (os->env)
        {
                os->env->lpVtbl->Release(os->env);
                os->env = NULL;
        }

        if (os->hwnd)
        {
                MSG msg;
                while (PeekMessageW(&msg, os->hwnd, WM_JENVIEW_DISPATCH, WM_JENVIEW_DISPATCH, PM_REMOVE))
                {
                        run_dispatch_task((jenview_dispatch_task *)msg.lParam);
                }

                SetWindowLongPtrW(os->hwnd, GWLP_USERDATA, 0);
                DestroyWindow(os->hwnd);
                os->hwnd = NULL;
        }

        if (os->hicon)
        {
                DestroyIcon(os->hicon);
                os->hicon = NULL;
        }

        if (os->dispatch_gate)
        {
                dispatch_gate_unref(os->dispatch_gate);
                os->dispatch_gate = NULL;
        }

        if (os->wv2_module)
        {
                FreeLibrary(os->wv2_module);
                os->wv2_module = NULL;
        }

        jenview_sys_free(os->uri_scheme);
        os->uri_scheme = NULL;

        if (os->com_initialized)
        {
                CoUninitialize();
                os->com_initialized = false;
        }

        jenview_sys_free(os);
}


void jenview_os_run(jenview_os_state *os)
{
        if (!os || !os->hwnd || os->is_running)
        {
                return;
        }

        ShowWindow(os->hwnd, SW_SHOW);
        UpdateWindow(os->hwnd);
        resize_webview_to_client(os);

        os->is_running = true;

        MSG msg;
        while (os->is_running && GetMessageW(&msg, NULL, 0, 0) > 0)
        {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
        }

        os->is_running = false;
}


void jenview_os_stop(jenview_os_state *os)
{
        if (!os || !os->is_running)
        {
                return;
        }

        os->is_running = false;
        PostQuitMessage(0);
}


bool jenview_os_dispatch(jenview_os_state *os, jenview_os_dispatch_fn fn, void *user_data)
{
        if (!os || !os->dispatch_gate || !os->hwnd || !fn)
        {
                jenview_sys_set_error("cannot dispatch");
                return false;
        }

        jenview_dispatch_gate *gate = os->dispatch_gate;

        jenview_dispatch_task *task = (jenview_dispatch_task *)jenview_sys_malloc(sizeof(jenview_dispatch_task));
        if (!task)
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        EnterCriticalSection(&gate->lock);
        if (!gate->alive)
        {
                LeaveCriticalSection(&gate->lock);
                jenview_sys_free(task);
                jenview_sys_set_error("cannot dispatch after window close");
                return false;
        }

        gate->refcount++;
        LeaveCriticalSection(&gate->lock);

        task->gate = gate;
        task->fn = fn;
        task->user_data = user_data;

        if (!PostMessageW(os->hwnd, WM_JENVIEW_DISPATCH, 0, (LPARAM)task))
        {
                dispatch_gate_unref(gate);
                jenview_sys_free(task);
                jenview_sys_set_error("failed to post dispatch message");
                return false;
        }

        return true;
}


void jenview_os_navigate(jenview_os_state *os, const char *url)
{
        if (!os || !os->webview || !url)
        {
                return;
        }

        char *mapped = map_app_url_to_virtual(os, url);
        if (!mapped)
        {
                return;
        }

        wchar_t *wurl = utf8_to_wide(mapped);
        jenview_sys_free(mapped);

        if (!wurl)
        {
                return;
        }

        os->internal_navigating = true;
        os->webview->lpVtbl->Navigate(os->webview, wurl);
        jenview_sys_free(wurl);
}


void jenview_os_eval_js(jenview_os_state *os, const char *script)
{
        if (!os || !os->webview || !script)
        {
                return;
        }

        wchar_t *wscript = utf8_to_wide(script);
        if (!wscript)
        {
                return;
        }

        os->webview->lpVtbl->ExecuteScript(os->webview, wscript, NULL);
        jenview_sys_free(wscript);
}


void jenview_os_set_title(jenview_os_state *os, const char *title)
{
        if (!os || !os->hwnd || !title)
        {
                return;
        }

        wchar_t *wtitle = utf8_to_wide(title);
        if (!wtitle)
        {
                return;
        }

        SetWindowTextW(os->hwnd, wtitle);
        jenview_sys_free(wtitle);
}


void jenview_os_set_size(jenview_os_state *os, int width, int height)
{
        if (!os || !os->hwnd)
        {
                return;
        }

        DWORD style = (DWORD)GetWindowLongW(os->hwnd, GWL_STYLE);
        DWORD ex_style = (DWORD)GetWindowLongW(os->hwnd, GWL_EXSTYLE);
        RECT rect = { 0, 0, width, height };
        AdjustWindowRectEx(&rect, style, FALSE, ex_style);

        SetWindowPos(
                os->hwnd,
                NULL,
                0,
                0,
                rect.right - rect.left,
                rect.bottom - rect.top,
                SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE
        );
}


void jenview_os_set_min_size(jenview_os_state *os, int width, int height)
{
        if (!os)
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
}


void jenview_os_set_max_size(jenview_os_state *os, int width, int height)
{
        if (!os)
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
}


void jenview_os_set_resizable(jenview_os_state *os, bool resizable)
{
        if (!os || !os->hwnd)
        {
                return;
        }

        LONG style = GetWindowLongW(os->hwnd, GWL_STYLE);
        if (resizable)
        {
                style |= (WS_THICKFRAME | WS_MAXIMIZEBOX);
        }
        else
        {
                style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
        }

        SetWindowLongW(os->hwnd, GWL_STYLE, style);
        SetWindowPos(
                os->hwnd,
                NULL,
                0,
                0,
                0,
                0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED
        );
}


void jenview_os_set_fullscreen(jenview_os_state *os, bool fullscreen)
{
        if (!os || !os->hwnd || os->is_fullscreen == fullscreen)
        {
                return;
        }

        if (fullscreen)
        {
                os->saved_style = (DWORD)GetWindowLongW(os->hwnd, GWL_STYLE);
                os->saved_placement.length = sizeof(WINDOWPLACEMENT);
                GetWindowPlacement(os->hwnd, &os->saved_placement);

                MONITORINFO mi = { 0 };
                mi.cbSize = sizeof(mi);
                if (GetMonitorInfoW(MonitorFromWindow(os->hwnd, MONITOR_DEFAULTTOPRIMARY), &mi))
                {
                        SetWindowLongW(os->hwnd, GWL_STYLE, (LONG)(os->saved_style & ~WS_OVERLAPPEDWINDOW));
                        SetWindowPos(
                                os->hwnd,
                                HWND_TOP,
                                mi.rcMonitor.left,
                                mi.rcMonitor.top,
                                mi.rcMonitor.right - mi.rcMonitor.left,
                                mi.rcMonitor.bottom - mi.rcMonitor.top,
                                SWP_NOOWNERZORDER | SWP_FRAMECHANGED
                        );
                        os->is_fullscreen = true;
                }
        }
        else
        {
                SetWindowLongW(os->hwnd, GWL_STYLE, (LONG)os->saved_style);
                SetWindowPlacement(os->hwnd, &os->saved_placement);
                SetWindowPos(
                        os->hwnd,
                        NULL,
                        0,
                        0,
                        0,
                        0,
                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED
                );
                os->is_fullscreen = false;
        }
}


void jenview_os_set_maximized(jenview_os_state *os, bool maximized)
{
        if (!os || !os->hwnd)
        {
                return;
        }

        ShowWindow(os->hwnd, maximized ? SW_MAXIMIZE : SW_RESTORE);
}


void jenview_os_minimize(jenview_os_state *os)
{
        if (!os || !os->hwnd)
        {
                return;
        }

        ShowWindow(os->hwnd, SW_MINIMIZE);
}


bool jenview_os_set_icon_mem(jenview_os_state *os, const void *data, size_t size)
{
        if (!os || !os->hwnd || !data || size == 0)
        {
                jenview_sys_set_error("invalid icon buffer");
                return false;
        }

        IWICImagingFactory *factory = NULL;
        HRESULT hr = CoCreateInstance(
                &CLSID_WICImagingFactory,
                NULL,
                CLSCTX_INPROC_SERVER,
                &IID_IWICImagingFactory,
                (void **)&factory
        );
        if (FAILED(hr) || !factory)
        {
                jenview_sys_set_error("failed to create WIC imaging factory");
                return false;
        }

        IStream *stream = SHCreateMemStream((const BYTE *)data, (UINT)size);
        if (!stream)
        {
                IWICImagingFactory_Release(factory);
                jenview_sys_set_error("out of memory");
                return false;
        }

        IWICBitmapDecoder *decoder = NULL;
        hr = IWICImagingFactory_CreateDecoderFromStream(
                factory,
                stream,
                NULL,
                WICDecodeMetadataCacheOnLoad,
                &decoder
        );
        IStream_Release(stream);

        if (FAILED(hr) || !decoder)
        {
                IWICImagingFactory_Release(factory);
                jenview_sys_set_error("failed to decode icon image");
                return false;
        }

        IWICBitmapFrameDecode *frame = NULL;
        hr = IWICBitmapDecoder_GetFrame(decoder, 0, &frame);
        IWICBitmapDecoder_Release(decoder);

        if (FAILED(hr) || !frame)
        {
                IWICImagingFactory_Release(factory);
                jenview_sys_set_error("failed to decode icon frame");
                return false;
        }

        IWICFormatConverter *converter = NULL;
        hr = IWICImagingFactory_CreateFormatConverter(factory, &converter);
        if (SUCCEEDED(hr) && converter)
        {
                hr = IWICFormatConverter_Initialize(
                        converter,
                        (IWICBitmapSource *)frame,
                        &GUID_WICPixelFormat32bppBGRA,
                        WICBitmapDitherTypeNone,
                        NULL,
                        0.0,
                        WICBitmapPaletteTypeCustom
                );
        }

        IWICBitmapFrameDecode_Release(frame);
        IWICImagingFactory_Release(factory);

        if (FAILED(hr) || !converter)
        {
                if (converter)
                {
                        IWICFormatConverter_Release(converter);
                }
                jenview_sys_set_error("failed to convert icon image");
                return false;
        }

        UINT width = 0;
        UINT height = 0;
        IWICFormatConverter_GetSize(converter, &width, &height);

        if (width == 0 || height == 0)
        {
                IWICFormatConverter_Release(converter);
                jenview_sys_set_error("invalid icon dimensions");
                return false;
        }

        BITMAPV5HEADER bi = { 0 };
        bi.bV5Size = sizeof(bi);
        bi.bV5Width = (LONG)width;
        bi.bV5Height = -(LONG)height;
        bi.bV5Planes = 1;
        bi.bV5BitCount = 32;
        bi.bV5Compression = BI_BITFIELDS;
        bi.bV5RedMask = 0x00FF0000;
        bi.bV5GreenMask = 0x0000FF00;
        bi.bV5BlueMask = 0x000000FF;
        bi.bV5AlphaMask = 0xFF000000;

        void *bits = NULL;
        HDC hdc = GetDC(NULL);
        HBITMAP color_bmp = CreateDIBSection(hdc, (BITMAPINFO *)&bi, DIB_RGB_COLORS, &bits, NULL, 0);
        ReleaseDC(NULL, hdc);

        if (!color_bmp || !bits)
        {
                IWICFormatConverter_Release(converter);
                jenview_sys_set_error("failed to create icon bitmap");
                return false;
        }

        UINT stride = width * 4;
        hr = IWICFormatConverter_CopyPixels(converter, NULL, stride, stride * height, (BYTE *)bits);
        IWICFormatConverter_Release(converter);

        if (FAILED(hr))
        {
                DeleteObject(color_bmp);
                jenview_sys_set_error("failed to copy icon pixels");
                return false;
        }

        HBITMAP mask_bmp = CreateBitmap((int)width, (int)height, 1, 1, NULL);
        ICONINFO ii = { 0 };
        ii.fIcon = TRUE;
        ii.hbmColor = color_bmp;
        ii.hbmMask = mask_bmp;

        HICON icon = CreateIconIndirect(&ii);
        DeleteObject(color_bmp);
        if (mask_bmp)
        {
                DeleteObject(mask_bmp);
        }

        if (!icon)
        {
                jenview_sys_set_error("failed to create Win32 icon");
                return false;
        }

        if (os->hicon)
        {
                DestroyIcon(os->hicon);
        }
        os->hicon = icon;

        SendMessageW(os->hwnd, WM_SETICON, ICON_BIG, (LPARAM)icon);
        SendMessageW(os->hwnd, WM_SETICON, ICON_SMALL, (LPARAM)icon);
        return true;
}


void jenview_os_set_devtools(jenview_os_state *os, bool enabled)
{
        if (!os || !os->webview)
        {
                return;
        }

        ICoreWebView2Settings *settings = NULL;
        if (SUCCEEDED(os->webview->lpVtbl->get_Settings(os->webview, &settings)) && settings)
        {
                settings->lpVtbl->put_AreDevToolsEnabled(settings, enabled ? TRUE : FALSE);
                settings->lpVtbl->Release(settings);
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

        wchar_t *wurl = utf8_to_wide(url);
        if (!wurl)
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        HINSTANCE res = ShellExecuteW(os->hwnd, L"open", wurl, NULL, NULL, SW_SHOWNORMAL);
        jenview_sys_free(wurl);

        if ((INT_PTR)res <= 32)
        {
                jenview_sys_set_error("failed to open URL with system browser");
                return false;
        }

        return true;
}




/* ============================================================================
 * Native Windows Common Item Dialogs (IFileOpenDialog / IFileSaveDialog)
 * ============================================================================ */

static void apply_win_filter(IFileDialog *dialog, const char *filter)
{
        if (!dialog || !filter || filter[0] == '\0')
        {
                return;
        }

        const char *pipe = jenview_sys_strchr(filter, '|');
        char *label = NULL;
        const char *spec_src = pipe ? (pipe + 1) : filter;

        if (pipe && pipe > filter)
        {
                size_t len = (size_t)(pipe - filter);
                label = (char *)jenview_sys_malloc(len + 1);
                if (label)
                {
                        jenview_sys_memcpy(label, filter, len);
                        label[len] = '\0';
                }
        }
        else
        {
                label = jenview_sys_strdup(filter);
        }

        size_t spec_len = jenview_sys_strlen(spec_src);
        char *spec_norm = (char *)jenview_sys_malloc(spec_len + 1);
        if (spec_norm)
        {
                for (size_t i = 0; i < spec_len; i++)
                {
                        spec_norm[i] = (spec_src[i] == ',') ? ';' : spec_src[i];
                }
                spec_norm[spec_len] = '\0';
        }

        wchar_t *wlabel = utf8_to_wide(label ? label : filter);
        wchar_t *wspec = utf8_to_wide(spec_norm ? spec_norm : spec_src);

        if (wlabel && wspec)
        {
                COMDLG_FILTERSPEC specs[2] =
                {
                        { wlabel, wspec },
                        { L"All Files", L"*.*" }
                };
                IFileDialog_SetFileTypes(dialog, 2, specs);
                IFileDialog_SetFileTypeIndex(dialog, 1);
        }

        jenview_sys_free(wlabel);
        jenview_sys_free(wspec);
        jenview_sys_free(label);
        jenview_sys_free(spec_norm);
}


static bool run_win_file_dialog(
        jenview_os_state *os,
        bool is_save,
        bool is_folder,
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

        IFileDialog *dialog = NULL;
        HRESULT hr = CoCreateInstance(
                is_save ? &CLSID_FileSaveDialog : &CLSID_FileOpenDialog,
                NULL,
                CLSCTX_INPROC_SERVER,
                is_save ? &IID_IFileSaveDialog : &IID_IFileOpenDialog,
                (void **)&dialog
        );
        if (FAILED(hr) || !dialog)
        {
                jenview_sys_set_error("failed to create Windows file dialog");
                return false;
        }

        DWORD options = 0;
        if (SUCCEEDED(IFileDialog_GetOptions(dialog, &options)))
        {
                options |= FOS_FORCEFILESYSTEM;
                if (is_folder)
                {
                        options |= FOS_PICKFOLDERS;
                }
                if (is_save)
                {
                        options |= FOS_OVERWRITEPROMPT;
                }
                IFileDialog_SetOptions(dialog, options);
        }

        if (title && title[0] != '\0')
        {
                wchar_t *wtitle = utf8_to_wide(title);
                if (wtitle)
                {
                        IFileDialog_SetTitle(dialog, wtitle);
                        jenview_sys_free(wtitle);
                }
        }

        if (is_save && default_name && default_name[0] != '\0')
        {
                wchar_t *wname = utf8_to_wide(default_name);
                if (wname)
                {
                        IFileDialog_SetFileName(dialog, wname);
                        jenview_sys_free(wname);
                }
        }

        if (!is_folder)
        {
                apply_win_filter(dialog, filter);
        }

        hr = IFileDialog_Show(dialog, os->hwnd);
        if (FAILED(hr))
        {
                IFileDialog_Release(dialog);
                jenview_sys_set_error("dialog cancelled");
                return false;
        }

        IShellItem *item = NULL;
        hr = IFileDialog_GetResult(dialog, &item);
        IFileDialog_Release(dialog);

        if (FAILED(hr) || !item)
        {
                jenview_sys_set_error("failed to retrieve selected path");
                return false;
        }

        PWSTR wpath = NULL;
        hr = IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &wpath);
        IShellItem_Release(item);

        if (FAILED(hr) || !wpath)
        {
                jenview_sys_set_error("failed to retrieve selected path");
                return false;
        }

        char *utf8 = wide_to_utf8(wpath);
        CoTaskMemFree(wpath);

        if (!utf8)
        {
                jenview_sys_set_error("out of memory");
                return false;
        }

        size_t len = jenview_sys_strlen(utf8);
        bool ok = false;

        if (len < out_size)
        {
                jenview_sys_memcpy(out_path, utf8, len + 1);
                ok = true;
        }
        else
        {
                jenview_sys_set_error("selected path exceeds output buffer size");
        }

        jenview_sys_free(utf8);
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
        return run_win_file_dialog(os, false, false, title, NULL, filter, out_path, out_size);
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
        return run_win_file_dialog(os, true, false, title, default_name, filter, out_path, out_size);
}


bool jenview_os_dialog_pick_folder(
        jenview_os_state *os,
        const char *title,
        char *out_path,
        size_t out_size
)
{
        return run_win_file_dialog(os, false, true, title, NULL, NULL, out_path, out_size);
}

#else

typedef int jenview_windows_unused;

#endif
