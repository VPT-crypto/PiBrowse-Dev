#include <gtk/gtk.h>
#include <webkit/webkit.h>

#include <cstdio>
#include <string>

// Giai đoạn 3: PoC tối thiểu tích hợp WebKitGTK 6.0 vào cửa sổ GTK4 thuần.
// Mục tiêu: kiểm chứng sandbox (bwrap/xdg-dbus-proxy), JavaScriptCore, renderer/DMA-BUF,
// xử lý load-failed & web-process-terminated, và đo PSS/CPU thật theo từng tiến trình.

struct AppState {
    std::string initial_target;
    GtkWidget* window = nullptr;
};

static const char* load_event_name(WebKitLoadEvent event) {
    switch (event) {
        case WEBKIT_LOAD_STARTED: return "STARTED";
        case WEBKIT_LOAD_REDIRECTED: return "REDIRECTED";
        case WEBKIT_LOAD_COMMITTED: return "COMMITTED";
        case WEBKIT_LOAD_FINISHED: return "FINISHED";
        default: return "UNKNOWN";
    }
}

static const char* termination_reason_name(WebKitWebProcessTerminationReason reason) {
    switch (reason) {
        case WEBKIT_WEB_PROCESS_CRASHED: return "CRASHED";
        case WEBKIT_WEB_PROCESS_EXCEEDED_MEMORY_LIMIT: return "EXCEEDED_MEMORY_LIMIT";
        case WEBKIT_WEB_PROCESS_TERMINATED_BY_API: return "TERMINATED_BY_API";
        default: return "UNKNOWN";
    }
}

static void on_load_changed(WebKitWebView* web_view, WebKitLoadEvent event, gpointer /*user_data*/) {
    const char* uri = webkit_web_view_get_uri(web_view);
    g_print("[PiBrowse] load-changed: %s | uri=%s\n", load_event_name(event), uri ? uri : "(null)");
    fflush(stdout);
}

static gboolean on_load_failed(WebKitWebView* /*web_view*/,
                               WebKitLoadEvent event,
                               const gchar* failing_uri,
                               GError* error,
                               gpointer /*user_data*/) {
    g_printerr("[PiBrowse] load-failed: %s | uri=%s | err=%s\n",
               load_event_name(event),
               failing_uri ? failing_uri : "(null)",
               error ? error->message : "(unknown)");
    fflush(stderr);
    return FALSE;
}

static void on_web_process_terminated(WebKitWebView* /*web_view*/,
                                      WebKitWebProcessTerminationReason reason,
                                      gpointer /*user_data*/) {
    g_printerr("[PiBrowse] web-process-terminated: %s\n", termination_reason_name(reason));
    fflush(stderr);
}

static void on_title_changed(GObject* object, GParamSpec* /*pspec*/, gpointer user_data) {
    auto* state = static_cast<AppState*>(user_data);
    WebKitWebView* web_view = WEBKIT_WEB_VIEW(object);
    const char* title = webkit_web_view_get_title(web_view);
    if (title && title[0] != '\0') {
        g_print("[PiBrowse] title: %s\n", title);
        fflush(stdout);
        if (state->window) {
            std::string win_title = std::string("PiBrowse Stage 3 - ") + title;
            gtk_window_set_title(GTK_WINDOW(state->window), win_title.c_str());
        }
    }
}

static void on_activate(GtkApplication* app, gpointer user_data) {
    auto* state = static_cast<AppState*>(user_data);

    GtkWidget* window = gtk_application_window_new(app);
    state->window = window;
    gtk_window_set_title(GTK_WINDOW(window), "PiBrowse - Giai đoạn 3 (WebKitGTK 6.0)");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 480);

    // Dùng chung 1 NetworkSession, 1 WebContext và bật JavaScript (tắt dev tools ở Release)
    WebKitNetworkSession* session = webkit_network_session_get_default();
    WebKitWebContext* context = webkit_web_context_get_default();

    WebKitSettings* settings = webkit_settings_new();
    webkit_settings_set_enable_javascript(settings, TRUE);
    webkit_settings_set_enable_developer_extras(settings, FALSE);

    GtkWidget* web_widget = GTK_WIDGET(g_object_new(
        WEBKIT_TYPE_WEB_VIEW,
        "network-session", session,
        "web-context", context,
        "settings", settings,
        nullptr
    ));
    g_object_unref(settings);

    WebKitWebView* web_view = WEBKIT_WEB_VIEW(web_widget);
    g_signal_connect(web_view, "load-changed", G_CALLBACK(on_load_changed), state);
    g_signal_connect(web_view, "load-failed", G_CALLBACK(on_load_failed), state);
    g_signal_connect(web_view, "web-process-terminated", G_CALLBACK(on_web_process_terminated), state);
    g_signal_connect(web_view, "notify::title", G_CALLBACK(on_title_changed), state);

    // Không bọc WebKitWebView trong GtkScrolledWindow
    gtk_window_set_child(GTK_WINDOW(window), web_widget);
    gtk_window_present(GTK_WINDOW(window));

    if (state->initial_target.empty() || state->initial_target == "selftest") {
        // Trang HTML nội bộ kiểm chứng nhanh engine + JavaScript (không phụ thuộc mạng)
        static const char* kSelfTestHtml =
            "<!doctype html><html lang='vi'><head><meta charset='utf-8'>"
            "<title>SelfTest</title>"
            "<style>body{font-family:sans-serif;background:#fff;color:#222;margin:24px;}"
            "#js{font-weight:bold;color:#b00;}</style></head>"
            "<body><h2>PiBrowse - Giai đoạn 3 (WebKitGTK 6.0)</h2>"
            "<p>Trạng thái JavaScript: <span id='js'>Chưa chạy</span></p>"
            "<p id='ua'></p>"
            "<script>"
            "document.getElementById('js').textContent='HOẠT ĐỘNG TỐT';"
            "document.getElementById('js').style.color='#0a7d2c';"
            "document.getElementById('ua').textContent='User-Agent: '+navigator.userAgent;"
            "document.title='JS_OK';"
            "</script></body></html>";
        webkit_web_view_load_html(web_view, kSelfTestHtml, nullptr);
    } else {
        webkit_web_view_load_uri(web_view, state->initial_target.c_str());
    }
}

int main(int argc, char* argv[]) {
    AppState state;
    int gtk_argc = 1;
    char* gtk_argv[] = {argv[0], nullptr};

    if (argc >= 2 && argv[1] && argv[1][0] != '\0') {
        state.initial_target = argv[1];
    }

    GtkApplication* app = gtk_application_new("com.pibrowse.browser", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &state);

    const int status = g_application_run(G_APPLICATION(app), gtk_argc, gtk_argv);
    g_object_unref(app);
    return status;
}
