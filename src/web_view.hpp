#pragma once

#include "storage.hpp"

#include <gtk/gtk.h>
#include <webkit/webkit.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace pibrowse {

struct DownloadItem {
    int id = 0;
    WebKitDownload* download = nullptr;
    std::string url;
    std::string filename;
    std::string dest_path;
    double progress = 0.0;
    bool finished = false;
    bool failed = false;
    std::string error;
};

struct SystemMemoryStats {
    long total_mb = 0;
    long available_mb = 0;
    long app_rss_mb = 0;
};

// Read live memory numbers directly from /proc (zero subprocess spawning)
SystemMemoryStats read_system_memory_stats();

// Shared WebKitGTK 6.0 resources across all tabs to keep RAM/process count minimal
class SharedWebContext {
public:
    SharedWebContext();
    ~SharedWebContext();

    SharedWebContext(const SharedWebContext&) = delete;
    SharedWebContext& operator=(const SharedWebContext&) = delete;

    WebKitNetworkSession* session() const { return session_; }
    WebKitWebContext* context() const { return context_; }
    WebKitSettings* settings() const { return settings_; }
    WebKitUserContentManager* content_manager() const { return content_manager_; }
    BrowserStorage& storage() { return storage_; }
    const BrowserStorage& storage() const { return storage_; }
    BrowserSettings& browser_settings() { return browser_settings_; }
    const BrowserSettings& browser_settings() const { return browser_settings_; }

    void apply_browser_settings();
    void save_settings();
    void set_adblock_enabled(bool enabled);
    void set_mobile_ua_enabled(bool enabled);
    void clear_memory_cache(std::function<void(bool)> done = {});
    void clear_disk_cache(std::function<void(bool)> done = {});

    const std::vector<std::shared_ptr<DownloadItem>>& downloads() const { return downloads_; }
    void set_downloads_changed_callback(std::function<void()> cb) {
        on_downloads_changed_ = std::move(cb);
    }
    void cancel_download(int id);
    void clear_finished_downloads();

    std::string cache_dir() const { return cache_dir_; }

private:
    void init_content_filter();
    void attach_filter_if_enabled();
    static void on_filter_load_done(GObject* source, GAsyncResult* res, gpointer user_data);
    static void on_filter_save_done(GObject* source, GAsyncResult* res, gpointer user_data);
    static void on_download_started(WebKitNetworkSession* session, WebKitDownload* download, gpointer user_data);
    static gboolean on_download_decide_dest(WebKitDownload* download, const gchar* suggested, gpointer user_data);
    static void on_download_progress(GObject* obj, GParamSpec* pspec, gpointer user_data);
    static void on_download_finished(WebKitDownload* download, gpointer user_data);
    static void on_download_failed(WebKitDownload* download, GError* error, gpointer user_data);

    std::string data_dir_;
    std::string cache_dir_;
    BrowserStorage storage_;
    BrowserSettings browser_settings_;

    WebKitNetworkSession* session_ = nullptr;
    WebKitWebContext* context_ = nullptr;
    WebKitSettings* settings_ = nullptr;
    WebKitUserContentManager* content_manager_ = nullptr;
    WebKitUserContentFilterStore* filter_store_ = nullptr;
    WebKitUserContentFilter* adblock_filter_ = nullptr;
    std::string default_ua_;
    bool alive_ = true;

    gulong sig_download_started_ = 0;
    int next_download_id_ = 1;
    std::vector<std::shared_ptr<DownloadItem>> downloads_;
    std::function<void()> on_downloads_changed_;
};

struct WebViewCallbacks {
    std::function<void()> on_state_changed;
    std::function<void(const std::string& title, const std::string& url)> on_page_committed;
    std::function<void(const std::string& url)> on_open_new_tab;
    std::function<void(const std::string& reason)> on_process_terminated;
    std::function<void(const std::string& url)> on_hover_url;
    std::function<void(bool entering)> on_fullscreen_changed;
    std::function<void()> on_close_requested;
};

// Lightweight RAII wrapper around WebKitWebView with full signal cleanup
class WebView {
public:
    WebView(SharedWebContext& shared, WebViewCallbacks callbacks);
    ~WebView();

    WebView(const WebView&) = delete;
    WebView& operator=(const WebView&) = delete;

    GtkWidget* widget() const { return view_; }

    void load_uri(const std::string& uri);
    void go_back();
    void go_forward();
    void reload();
    void stop_loading();

    void set_zoom_level(double zoom);
    double zoom_level() const;

    void find_text(const std::string& query, bool backwards = false, bool case_sensitive = false);
    void find_next();
    void find_previous();
    void find_finish();

    bool can_go_back() const;
    bool can_go_forward() const;
    bool is_loading() const { return is_loading_; }
    bool is_playing_audio() const;
    double progress() const { return progress_; }
    std::string uri() const;
    std::string title() const;

private:
    void disconnect_signals();

    static void on_load_changed(WebKitWebView* view, WebKitLoadEvent event, gpointer user_data);
    static gboolean on_load_failed(WebKitWebView* view, WebKitLoadEvent event,
                                   const gchar* failing_uri, GError* error, gpointer user_data);
    static gboolean on_tls_error(WebKitWebView* view, const gchar* failing_uri,
                                 GTlsCertificate* cert, GTlsCertificateFlags errors, gpointer user_data);
    static void on_progress_changed(GObject* obj, GParamSpec* pspec, gpointer user_data);
    static void on_title_changed(GObject* obj, GParamSpec* pspec, gpointer user_data);
    static void on_uri_changed(GObject* obj, GParamSpec* pspec, gpointer user_data);
    static void on_audio_changed(GObject* obj, GParamSpec* pspec, gpointer user_data);
    static void on_mouse_target_changed(WebKitWebView* view, WebKitHitTestResult* hit,
                                        guint modifiers, gpointer user_data);
    static gboolean on_enter_fullscreen(WebKitWebView* view, gpointer user_data);
    static gboolean on_leave_fullscreen(WebKitWebView* view, gpointer user_data);
    static void on_close_requested(WebKitWebView* view, gpointer user_data);
    static gboolean on_decide_policy(WebKitWebView* view, WebKitPolicyDecision* decision,
                                     WebKitPolicyDecisionType type, gpointer user_data);
    static void on_web_process_terminated(WebKitWebView* view,
                                          WebKitWebProcessTerminationReason reason,
                                          gpointer user_data);

    GtkWidget* view_ = nullptr;
    WebViewCallbacks callbacks_;
    bool is_loading_ = false;
    double progress_ = 0.0;
    std::string last_hover_url_;
    std::string last_find_query_;
    bool last_find_case_sensitive_ = false;

    gulong sig_load_changed_ = 0;
    gulong sig_load_failed_ = 0;
    gulong sig_tls_error_ = 0;
    gulong sig_progress_ = 0;
    gulong sig_title_ = 0;
    gulong sig_uri_ = 0;
    gulong sig_audio_ = 0;
    gulong sig_hover_ = 0;
    gulong sig_enter_fs_ = 0;
    gulong sig_leave_fs_ = 0;
    gulong sig_close_ = 0;
    gulong sig_policy_ = 0;
    gulong sig_terminated_ = 0;
};

}  // namespace pibrowse
