#include "web_view.hpp"

#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace pibrowse {
namespace {

constexpr const char* kFilterId = "pibrowse-lite-shield-v1";
constexpr const char* kMobileUserAgent =
    "Mozilla/5.0 (Linux; Android 13; Mobile) AppleWebKit/605.1.15 "
    "(KHTML, like Gecko) Version/17.0 Mobile/15E148 Safari/604.1";

// Compact native WebKit content-blocker ruleset (zero JS overhead).
// Blocks common third-party ad/tracker/telemetry hosts while keeping core site JS and video working.
constexpr const char* kAdblockRulesJson = R"json([
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?doubleclick\\.net(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?googlesyndication\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?googleadservices\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?googletagmanager\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?google-analytics\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?adservice\\.google\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?scorecardresearch\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?taboola\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?outbrain\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?criteo\\.(com|net)(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?pubmatic\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?rubiconproject\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?adnxs\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?openx\\.net(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?amazon-adsystem\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?hotjar\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?clarity\\.ms(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?mixpanel\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?segment\\.io(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?amplitude\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?ads-twitter\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?analytics\\.tiktok\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?bat\\.bing\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?connect\\.facebook\\.net(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?media\\.net(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?popads\\.net(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?propellerads\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?ads\\.yahoo\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?quantserve\\.com(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?branch\\.io(/|$)"},"action":{"type":"block"}},
  {"trigger":{"url-filter":"^https?://([^/]+\\.)?sentry\\.io(/|$)"},"action":{"type":"block"}}
])json";

std::string html_escape(const std::string& input) {
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        switch (c) {
            case '&': out.append("&amp;"); break;
            case '<': out.append("&lt;"); break;
            case '>': out.append("&gt;"); break;
            case '"': out.append("&quot;"); break;
            case '\'': out.append("&#39;"); break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

std::string build_error_html(const std::string& heading,
                             const std::string& uri,
                             const std::string& message,
                             bool show_retry = true) {
    std::string retry_btn;
    if (show_retry && !uri.empty()) {
        retry_btn = "<a href='" + html_escape(uri) + "'>Try again</a>";
    }
    return "<!doctype html><html><head><meta charset='utf-8'>"
           "<meta name='viewport' content='width=device-width,initial-scale=1'>"
           "<title>" + html_escape(heading) + "</title>"
           "<style>"
           "body{font-family:sans-serif;background:#fff;color:#202124;margin:48px auto;max-width:560px;padding:0 20px;line-height:1.5;}"
           "h1{font-size:20px;margin:0 0 8px;}p{color:#5f6368;font-size:14px;word-break:break-word;}"
           "a{display:inline-block;margin-top:12px;padding:8px 14px;background:#202124;color:#fff;border-radius:6px;text-decoration:none;font-size:13px;}"
           "</style></head><body>"
           "<h1>" + html_escape(heading) + "</h1>"
           "<p><strong>URL:</strong> " + html_escape(uri) + "</p>"
           "<p><strong>Details:</strong> " + html_escape(message) + "</p>" +
           retry_btn +
           "</body></html>";
}

std::string build_unique_download_path(const std::string& dir, const std::string& raw_name) {
    const std::string clean = sanitize_filename(raw_name);
    std::string candidate = dir + "/" + clean;
    if (!g_file_test(candidate.c_str(), G_FILE_TEST_EXISTS)) {
        return candidate;
    }
    const size_t dot = clean.rfind('.');
    const std::string stem = (dot == std::string::npos) ? clean : clean.substr(0, dot);
    const std::string ext = (dot == std::string::npos) ? "" : clean.substr(dot);
    for (int i = 1; i < 1000; ++i) {
        candidate = dir + "/" + stem + " (" + std::to_string(i) + ")" + ext;
        if (!g_file_test(candidate.c_str(), G_FILE_TEST_EXISTS)) {
            return candidate;
        }
    }
    return dir + "/" + clean;
}

std::string make_dir_string(const gchar* base, const char* leaf) {
    gchar* path = g_build_filename(base, leaf, nullptr);
    g_mkdir_with_parents(path, 0700);
    std::string out(path);
    g_free(path);
    return out;
}

struct ClearCacheCtx {
    std::function<void(bool)> done;
};

void on_clear_cache_done(GObject* source, GAsyncResult* res, gpointer user_data) {
    std::unique_ptr<ClearCacheCtx> ctx(static_cast<ClearCacheCtx*>(user_data));
    GError* err = nullptr;
    const gboolean ok = webkit_website_data_manager_clear_finish(
        WEBKIT_WEBSITE_DATA_MANAGER(source), res, &err);
    if (err) {
        g_error_free(err);
    }
    if (ctx->done) {
        ctx->done(ok == TRUE);
    }
}

struct DownloadSignalCtx {
    SharedWebContext* shared = nullptr;
    std::shared_ptr<DownloadItem> item;
};

void free_download_ctx(gpointer data, GClosure*) {
    delete static_cast<DownloadSignalCtx*>(data);
}

}  // namespace

SystemMemoryStats read_system_memory_stats() {
    SystemMemoryStats stats;
    std::ifstream meminfo("/proc/meminfo");
    if (meminfo.is_open()) {
        std::string key;
        long value_kb = 0;
        std::string unit;
        while (meminfo >> key >> value_kb >> unit) {
            if (key == "MemTotal:") {
                stats.total_mb = value_kb / 1024;
            } else if (key == "MemAvailable:") {
                stats.available_mb = value_kb / 1024;
            }
        }
    }
    std::ifstream statm("/proc/self/statm");
    if (statm.is_open()) {
        long size_pages = 0;
        long rss_pages = 0;
        if (statm >> size_pages >> rss_pages) {
            const long page_kb = sysconf(_SC_PAGESIZE) / 1024;
            stats.app_rss_mb = (rss_pages * page_kb) / 1024;
        }
    }
    return stats;
}

SharedWebContext::SharedWebContext()
    : data_dir_(make_dir_string(g_get_user_data_dir(), "pibrowse")),
      cache_dir_(make_dir_string(g_get_user_cache_dir(), "pibrowse")),
      storage_(data_dir_),
      browser_settings_(storage_.load_settings()) {
    session_ = webkit_network_session_new(data_dir_.c_str(), cache_dir_.c_str());

    // Enforce tight memory pressure limits tailored for 425 MiB usable RAM on Pi Zero 2 W
    WebKitMemoryPressureSettings* net_mem = webkit_memory_pressure_settings_new();
    webkit_memory_pressure_settings_set_memory_limit(net_mem, 48);
    webkit_memory_pressure_settings_set_conservative_threshold(net_mem, 0.40);
    webkit_memory_pressure_settings_set_strict_threshold(net_mem, 0.65);
    webkit_memory_pressure_settings_set_kill_threshold(net_mem, 0.0);
    webkit_memory_pressure_settings_set_poll_interval(net_mem, 5.0);
    webkit_network_session_set_memory_pressure_settings(session_, net_mem);
    webkit_memory_pressure_settings_free(net_mem);

    WebKitMemoryPressureSettings* web_mem = webkit_memory_pressure_settings_new();
    webkit_memory_pressure_settings_set_memory_limit(web_mem, 180);
    webkit_memory_pressure_settings_set_conservative_threshold(web_mem, 0.35);
    webkit_memory_pressure_settings_set_strict_threshold(web_mem, 0.55);
    // Keep kill_threshold at 0.0 so WebKit runs aggressive GC instead of killing active video tabs
    webkit_memory_pressure_settings_set_kill_threshold(web_mem, 0.0);
    webkit_memory_pressure_settings_set_poll_interval(web_mem, 3.0);

    context_ = WEBKIT_WEB_CONTEXT(g_object_new(
        WEBKIT_TYPE_WEB_CONTEXT,
        "memory-pressure-settings", web_mem,
        nullptr));
    webkit_memory_pressure_settings_free(web_mem);

    // DOCUMENT_VIEWER keeps in-memory cache minimal while disk HTTP cache still speeds up reloads
    webkit_web_context_set_cache_model(context_, WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER);
    webkit_web_context_set_spell_checking_enabled(context_, FALSE);

    settings_ = webkit_settings_new();
    const char* ua = webkit_settings_get_user_agent(settings_);
    if (ua) {
        default_ua_ = ua;
    }

    // Core features + HTML5/MSE video playback
    webkit_settings_set_enable_javascript(settings_, TRUE);
    webkit_settings_set_enable_media(settings_, TRUE);
    webkit_settings_set_enable_mediasource(settings_, TRUE);
    webkit_settings_set_enable_media_capabilities(settings_, TRUE);
    webkit_settings_set_enable_webaudio(settings_, TRUE);
    webkit_settings_set_media_playback_requires_user_gesture(settings_, TRUE);
    webkit_settings_set_enable_site_specific_quirks(settings_, TRUE);
    webkit_settings_set_enable_dns_prefetching(settings_, TRUE);

    // Aggressive RAM/CPU savings without breaking JavaScript or video
    webkit_settings_set_enable_page_cache(settings_, FALSE);
    webkit_settings_set_enable_smooth_scrolling(settings_, FALSE);
    webkit_settings_set_enable_webgl(settings_, FALSE);
    webkit_settings_set_enable_webrtc(settings_, FALSE);
    webkit_settings_set_enable_media_stream(settings_, FALSE);
    webkit_settings_set_enable_developer_extras(settings_, FALSE);
    webkit_settings_set_hardware_acceleration_policy(
        settings_, WEBKIT_HARDWARE_ACCELERATION_POLICY_ON_DEMAND);

    apply_browser_settings();

    content_manager_ = webkit_user_content_manager_new();
    init_content_filter();

    sig_download_started_ = g_signal_connect(
        session_, "download-started", G_CALLBACK(on_download_started), this);
}

SharedWebContext::~SharedWebContext() {
    alive_ = false;
    if (session_ && sig_download_started_ != 0 &&
        g_signal_handler_is_connected(session_, sig_download_started_)) {
        g_signal_handler_disconnect(session_, sig_download_started_);
    }
    for (auto& d : downloads_) {
        if (d->download) {
            g_object_unref(d->download);
            d->download = nullptr;
        }
    }
    downloads_.clear();

    if (adblock_filter_) {
        webkit_user_content_filter_unref(adblock_filter_);
        adblock_filter_ = nullptr;
    }
    if (filter_store_) {
        g_object_unref(filter_store_);
        filter_store_ = nullptr;
    }
    if (content_manager_) {
        g_object_unref(content_manager_);
        content_manager_ = nullptr;
    }
    if (settings_) {
        g_object_unref(settings_);
        settings_ = nullptr;
    }
    if (context_) {
        g_object_unref(context_);
        context_ = nullptr;
    }
    if (session_) {
        g_object_unref(session_);
        session_ = nullptr;
    }
}

void SharedWebContext::apply_browser_settings() {
    if (!settings_) {
        return;
    }
    if (browser_settings_.mobile_ua) {
        webkit_settings_set_user_agent(settings_, kMobileUserAgent);
    } else if (!default_ua_.empty()) {
        webkit_settings_set_user_agent(settings_, default_ua_.c_str());
    }
}

void SharedWebContext::save_settings() {
    storage_.save_settings(browser_settings_);
}

void SharedWebContext::set_adblock_enabled(bool enabled) {
    browser_settings_.adblock_enabled = enabled;
    save_settings();
    if (!content_manager_) {
        return;
    }
    webkit_user_content_manager_remove_all_filters(content_manager_);
    if (enabled && adblock_filter_) {
        webkit_user_content_manager_add_filter(content_manager_, adblock_filter_);
    }
}

void SharedWebContext::set_mobile_ua_enabled(bool enabled) {
    browser_settings_.mobile_ua = enabled;
    apply_browser_settings();
    save_settings();
}

void SharedWebContext::clear_memory_cache(std::function<void(bool)> done) {
    WebKitWebsiteDataManager* mgr = webkit_network_session_get_website_data_manager(session_);
    auto* ctx = new ClearCacheCtx{std::move(done)};
    webkit_website_data_manager_clear(
        mgr, WEBKIT_WEBSITE_DATA_MEMORY_CACHE, 0, nullptr, on_clear_cache_done, ctx);
}

void SharedWebContext::clear_disk_cache(std::function<void(bool)> done) {
    WebKitWebsiteDataManager* mgr = webkit_network_session_get_website_data_manager(session_);
    auto* ctx = new ClearCacheCtx{std::move(done)};
    const WebKitWebsiteDataTypes types = static_cast<WebKitWebsiteDataTypes>(
        WEBKIT_WEBSITE_DATA_MEMORY_CACHE | WEBKIT_WEBSITE_DATA_DISK_CACHE);
    webkit_website_data_manager_clear(mgr, types, 0, nullptr, on_clear_cache_done, ctx);
}

void SharedWebContext::init_content_filter() {
    const std::string filter_dir = make_dir_string(cache_dir_.c_str(), "filters");
    filter_store_ = webkit_user_content_filter_store_new(filter_dir.c_str());
    webkit_user_content_filter_store_load(
        filter_store_, kFilterId, nullptr, on_filter_load_done, this);
}

void SharedWebContext::attach_filter_if_enabled() {
    if (!content_manager_ || !adblock_filter_) {
        return;
    }
    webkit_user_content_manager_remove_all_filters(content_manager_);
    if (browser_settings_.adblock_enabled) {
        webkit_user_content_manager_add_filter(content_manager_, adblock_filter_);
    }
}

void SharedWebContext::on_filter_load_done(GObject* source, GAsyncResult* res, gpointer user_data) {
    auto* self = static_cast<SharedWebContext*>(user_data);
    if (!self->alive_) {
        return;
    }
    GError* err = nullptr;
    WebKitUserContentFilter* filter = webkit_user_content_filter_store_load_finish(
        WEBKIT_USER_CONTENT_FILTER_STORE(source), res, &err);
    if (filter) {
        self->adblock_filter_ = filter;
        self->attach_filter_if_enabled();
        return;
    }
    if (err) {
        g_error_free(err);
    }
    // Compile once on first run and cache on disk
    GBytes* rules = g_bytes_new_static(kAdblockRulesJson, std::strlen(kAdblockRulesJson));
    webkit_user_content_filter_store_save(
        WEBKIT_USER_CONTENT_FILTER_STORE(source), kFilterId, rules, nullptr, on_filter_save_done, self);
    g_bytes_unref(rules);
}

void SharedWebContext::on_filter_save_done(GObject* source, GAsyncResult* res, gpointer user_data) {
    auto* self = static_cast<SharedWebContext*>(user_data);
    if (!self->alive_) {
        return;
    }
    GError* err = nullptr;
    WebKitUserContentFilter* filter = webkit_user_content_filter_store_save_finish(
        WEBKIT_USER_CONTENT_FILTER_STORE(source), res, &err);
    if (filter) {
        self->adblock_filter_ = filter;
        self->attach_filter_if_enabled();
    } else if (err) {
        std::fprintf(stderr, "[PiBrowse] Content filter compile failed: %s\n", err->message);
        g_error_free(err);
    }
}

void SharedWebContext::on_download_started(WebKitNetworkSession*, WebKitDownload* download, gpointer user_data) {
    auto* self = static_cast<SharedWebContext*>(user_data);
    if (!self->alive_) {
        return;
    }
    auto item = std::make_shared<DownloadItem>();
    item->id = self->next_download_id_++;
    item->download = static_cast<WebKitDownload*>(g_object_ref(download));
    if (WebKitURIRequest* req = webkit_download_get_request(download)) {
        const char* u = webkit_uri_request_get_uri(req);
        if (u) {
            item->url = u;
        }
    }
    self->downloads_.insert(self->downloads_.begin(), item);
    if (self->downloads_.size() > 30) {
        if (self->downloads_.back()->finished || self->downloads_.back()->failed) {
            if (self->downloads_.back()->download) {
                g_object_unref(self->downloads_.back()->download);
            }
            self->downloads_.pop_back();
        }
    }

    g_signal_connect_data(download, "decide-destination", G_CALLBACK(on_download_decide_dest),
                          new DownloadSignalCtx{self, item}, free_download_ctx, G_CONNECT_DEFAULT);
    g_signal_connect_data(download, "notify::estimated-progress", G_CALLBACK(on_download_progress),
                          new DownloadSignalCtx{self, item}, free_download_ctx, G_CONNECT_DEFAULT);
    g_signal_connect_data(download, "finished", G_CALLBACK(on_download_finished),
                          new DownloadSignalCtx{self, item}, free_download_ctx, G_CONNECT_DEFAULT);
    g_signal_connect_data(download, "failed", G_CALLBACK(on_download_failed),
                          new DownloadSignalCtx{self, item}, free_download_ctx, G_CONNECT_DEFAULT);

    if (self->on_downloads_changed_) {
        self->on_downloads_changed_();
    }
}

gboolean SharedWebContext::on_download_decide_dest(WebKitDownload* download,
                                                   const gchar* suggested,
                                                   gpointer user_data) {
    auto* ctx = static_cast<DownloadSignalCtx*>(user_data);
    const gchar* dl_base = g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD);
    if (!dl_base || !*dl_base) {
        dl_base = g_get_home_dir();
    }
    g_mkdir_with_parents(dl_base, 0755);

    const std::string target_path = build_unique_download_path(
        dl_base, (suggested && *suggested) ? suggested : "download.bin");
    ctx->item->dest_path = target_path;
    ctx->item->filename = target_path.substr(target_path.find_last_of('/') + 1);

    GError* err = nullptr;
    gchar* file_uri = g_filename_to_uri(target_path.c_str(), nullptr, &err);
    if (file_uri) {
        webkit_download_set_destination(download, file_uri);
        g_free(file_uri);
    } else if (err) {
        ctx->item->failed = true;
        ctx->item->error = err->message;
        g_error_free(err);
    }

    if (ctx->shared && ctx->shared->alive_ && ctx->shared->on_downloads_changed_) {
        ctx->shared->on_downloads_changed_();
    }
    return TRUE;
}

void SharedWebContext::on_download_progress(GObject* obj, GParamSpec*, gpointer user_data) {
    auto* ctx = static_cast<DownloadSignalCtx*>(user_data);
    ctx->item->progress = webkit_download_get_estimated_progress(WEBKIT_DOWNLOAD(obj));
    if (ctx->shared && ctx->shared->alive_ && ctx->shared->on_downloads_changed_) {
        ctx->shared->on_downloads_changed_();
    }
}

void SharedWebContext::on_download_finished(WebKitDownload*, gpointer user_data) {
    auto* ctx = static_cast<DownloadSignalCtx*>(user_data);
    ctx->item->progress = 1.0;
    ctx->item->finished = true;
    if (ctx->item->download) {
        g_object_unref(ctx->item->download);
        ctx->item->download = nullptr;
    }
    if (ctx->shared && ctx->shared->alive_ && ctx->shared->on_downloads_changed_) {
        ctx->shared->on_downloads_changed_();
    }
}

void SharedWebContext::on_download_failed(WebKitDownload*, GError* error, gpointer user_data) {
    auto* ctx = static_cast<DownloadSignalCtx*>(user_data);
    ctx->item->failed = true;
    ctx->item->error = (error && error->message) ? error->message : "Download failed";
    if (ctx->item->download) {
        g_object_unref(ctx->item->download);
        ctx->item->download = nullptr;
    }
    if (ctx->shared && ctx->shared->alive_ && ctx->shared->on_downloads_changed_) {
        ctx->shared->on_downloads_changed_();
    }
}

void SharedWebContext::cancel_download(int id) {
    for (auto& d : downloads_) {
        if (d->id == id && d->download && !d->finished && !d->failed) {
            webkit_download_cancel(d->download);
            break;
        }
    }
}

void SharedWebContext::clear_finished_downloads() {
    auto it = downloads_.begin();
    while (it != downloads_.end()) {
        if ((*it)->finished || (*it)->failed) {
            it = downloads_.erase(it);
        } else {
            ++it;
        }
    }
    if (on_downloads_changed_) {
        on_downloads_changed_();
    }
}

WebView::WebView(SharedWebContext& shared, WebViewCallbacks callbacks)
    : callbacks_(std::move(callbacks)) {
    view_ = GTK_WIDGET(g_object_new(
        WEBKIT_TYPE_WEB_VIEW,
        "network-session", shared.session(),
        "web-context", shared.context(),
        "settings", shared.settings(),
        "user-content-manager", shared.content_manager(),
        nullptr));
    g_object_ref_sink(view_);

    gtk_widget_set_vexpand(view_, TRUE);
    gtk_widget_set_hexpand(view_, TRUE);
    webkit_web_view_set_zoom_level(WEBKIT_WEB_VIEW(view_), shared.browser_settings().default_zoom);

    sig_load_changed_ = g_signal_connect(view_, "load-changed", G_CALLBACK(on_load_changed), this);
    sig_load_failed_ = g_signal_connect(view_, "load-failed", G_CALLBACK(on_load_failed), this);
    sig_tls_error_ = g_signal_connect(view_, "load-failed-with-tls-errors", G_CALLBACK(on_tls_error), this);
    sig_progress_ = g_signal_connect(view_, "notify::estimated-load-progress", G_CALLBACK(on_progress_changed), this);
    sig_title_ = g_signal_connect(view_, "notify::title", G_CALLBACK(on_title_changed), this);
    sig_uri_ = g_signal_connect(view_, "notify::uri", G_CALLBACK(on_uri_changed), this);
    sig_audio_ = g_signal_connect(view_, "notify::is-playing-audio", G_CALLBACK(on_audio_changed), this);
    sig_hover_ = g_signal_connect(view_, "mouse-target-changed", G_CALLBACK(on_mouse_target_changed), this);
    sig_enter_fs_ = g_signal_connect(view_, "enter-fullscreen", G_CALLBACK(on_enter_fullscreen), this);
    sig_leave_fs_ = g_signal_connect(view_, "leave-fullscreen", G_CALLBACK(on_leave_fullscreen), this);
    sig_close_ = g_signal_connect(view_, "close", G_CALLBACK(on_close_requested), this);
    sig_policy_ = g_signal_connect(view_, "decide-policy", G_CALLBACK(on_decide_policy), this);
    sig_terminated_ = g_signal_connect(view_, "web-process-terminated", G_CALLBACK(on_web_process_terminated), this);
}

WebView::~WebView() {
    disconnect_signals();
    if (view_) {
        g_object_unref(view_);
        view_ = nullptr;
    }
}

void WebView::disconnect_signals() {
    if (!view_) {
        return;
    }
    const gulong ids[] = {
        sig_load_changed_, sig_load_failed_, sig_tls_error_, sig_progress_,
        sig_title_, sig_uri_, sig_audio_, sig_hover_, sig_enter_fs_,
        sig_leave_fs_, sig_close_, sig_policy_, sig_terminated_,
    };
    for (gulong id : ids) {
        if (id != 0 && g_signal_handler_is_connected(view_, id)) {
            g_signal_handler_disconnect(view_, id);
        }
    }
    sig_load_changed_ = sig_load_failed_ = sig_tls_error_ = sig_progress_ = 0;
    sig_title_ = sig_uri_ = sig_audio_ = sig_hover_ = 0;
    sig_enter_fs_ = sig_leave_fs_ = sig_close_ = sig_policy_ = sig_terminated_ = 0;
}

void WebView::load_uri(const std::string& uri) {
    if (view_ && !uri.empty()) {
        webkit_web_view_load_uri(WEBKIT_WEB_VIEW(view_), uri.c_str());
    }
}

void WebView::go_back() {
    if (view_ && can_go_back()) {
        webkit_web_view_go_back(WEBKIT_WEB_VIEW(view_));
    }
}

void WebView::go_forward() {
    if (view_ && can_go_forward()) {
        webkit_web_view_go_forward(WEBKIT_WEB_VIEW(view_));
    }
}

void WebView::reload() {
    if (view_) {
        webkit_web_view_reload(WEBKIT_WEB_VIEW(view_));
    }
}

void WebView::stop_loading() {
    if (view_) {
        webkit_web_view_stop_loading(WEBKIT_WEB_VIEW(view_));
    }
}

void WebView::set_zoom_level(double zoom) {
    if (!view_) {
        return;
    }
    if (zoom < 0.5) zoom = 0.5;
    if (zoom > 2.5) zoom = 2.5;
    webkit_web_view_set_zoom_level(WEBKIT_WEB_VIEW(view_), zoom);
}

double WebView::zoom_level() const {
    return view_ ? webkit_web_view_get_zoom_level(WEBKIT_WEB_VIEW(view_)) : 1.0;
}

void WebView::find_text(const std::string& query, bool backwards, bool case_sensitive) {
    if (!view_) {
        return;
    }
    WebKitFindController* fc = webkit_web_view_get_find_controller(WEBKIT_WEB_VIEW(view_));
    if (query.empty()) {
        webkit_find_controller_search_finish(fc);
        last_find_query_.clear();
        return;
    }
    guint32 opts = WEBKIT_FIND_OPTIONS_WRAP_AROUND;
    if (!case_sensitive) {
        opts |= WEBKIT_FIND_OPTIONS_CASE_INSENSITIVE;
    }
    if (backwards) {
        opts |= WEBKIT_FIND_OPTIONS_BACKWARDS;
    }
    last_find_query_ = query;
    last_find_case_sensitive_ = case_sensitive;
    webkit_find_controller_search(fc, query.c_str(), opts, 200);
}

void WebView::find_next() {
    if (!view_ || last_find_query_.empty()) {
        return;
    }
    webkit_find_controller_search_next(webkit_web_view_get_find_controller(WEBKIT_WEB_VIEW(view_)));
}

void WebView::find_previous() {
    if (!view_ || last_find_query_.empty()) {
        return;
    }
    webkit_find_controller_search_previous(webkit_web_view_get_find_controller(WEBKIT_WEB_VIEW(view_)));
}

void WebView::find_finish() {
    if (!view_) {
        return;
    }
    last_find_query_.clear();
    webkit_find_controller_search_finish(webkit_web_view_get_find_controller(WEBKIT_WEB_VIEW(view_)));
}

bool WebView::can_go_back() const {
    return view_ && webkit_web_view_can_go_back(WEBKIT_WEB_VIEW(view_));
}

bool WebView::can_go_forward() const {
    return view_ && webkit_web_view_can_go_forward(WEBKIT_WEB_VIEW(view_));
}

bool WebView::is_playing_audio() const {
    return view_ && webkit_web_view_is_playing_audio(WEBKIT_WEB_VIEW(view_));
}

std::string WebView::uri() const {
    if (!view_) {
        return "";
    }
    const char* s = webkit_web_view_get_uri(WEBKIT_WEB_VIEW(view_));
    return s ? s : "";
}

std::string WebView::title() const {
    if (!view_) {
        return "";
    }
    const char* s = webkit_web_view_get_title(WEBKIT_WEB_VIEW(view_));
    return s ? s : "";
}

void WebView::on_load_changed(WebKitWebView*, WebKitLoadEvent event, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (event == WEBKIT_LOAD_STARTED || event == WEBKIT_LOAD_REDIRECTED || event == WEBKIT_LOAD_COMMITTED) {
        self->is_loading_ = true;
    } else if (event == WEBKIT_LOAD_FINISHED) {
        self->is_loading_ = false;
        self->progress_ = 0.0;
        if (self->callbacks_.on_page_committed) {
            self->callbacks_.on_page_committed(self->title(), self->uri());
        }
    }
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed();
    }
}

gboolean WebView::on_load_failed(WebKitWebView* view, WebKitLoadEvent,
                                 const gchar* failing_uri, GError* error, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (error && g_error_matches(error, WEBKIT_NETWORK_ERROR, WEBKIT_NETWORK_ERROR_CANCELLED)) {
        return TRUE;
    }
    self->is_loading_ = false;
    self->progress_ = 0.0;
    const std::string uri = failing_uri ? failing_uri : "";
    const std::string msg = (error && error->message) ? error->message : "Network error or invalid address.";
    const std::string html = build_error_html("Unable to load page", uri, msg, true);
    webkit_web_view_load_alternate_html(view, html.c_str(), uri.c_str(), nullptr);
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed();
    }
    return TRUE;
}

gboolean WebView::on_tls_error(WebKitWebView* view, const gchar* failing_uri,
                               GTlsCertificate*, GTlsCertificateFlags, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    self->is_loading_ = false;
    self->progress_ = 0.0;
    const std::string uri = failing_uri ? failing_uri : "";
    const std::string html = build_error_html(
        "Untrusted TLS certificate",
        uri,
        "The site's HTTPS certificate could not be verified. Connection blocked for safety.",
        false);
    webkit_web_view_load_alternate_html(view, html.c_str(), uri.c_str(), nullptr);
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed();
    }
    return TRUE;
}

void WebView::on_progress_changed(GObject* obj, GParamSpec*, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    self->progress_ = webkit_web_view_get_estimated_load_progress(WEBKIT_WEB_VIEW(obj));
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed();
    }
}

void WebView::on_title_changed(GObject*, GParamSpec*, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed();
    }
}

void WebView::on_uri_changed(GObject*, GParamSpec*, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed();
    }
}

void WebView::on_audio_changed(GObject*, GParamSpec*, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed();
    }
}

void WebView::on_mouse_target_changed(WebKitWebView*, WebKitHitTestResult* hit,
                                      guint, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    std::string url;
    if (hit && webkit_hit_test_result_context_is_link(hit)) {
        const char* u = webkit_hit_test_result_get_link_uri(hit);
        if (u) {
            url = u;
        }
    }
    if (url != self->last_hover_url_) {
        self->last_hover_url_ = url;
        if (self->callbacks_.on_hover_url) {
            self->callbacks_.on_hover_url(url);
        }
    }
}

gboolean WebView::on_enter_fullscreen(WebKitWebView*, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (self->callbacks_.on_fullscreen_changed) {
        self->callbacks_.on_fullscreen_changed(true);
    }
    return FALSE;
}

gboolean WebView::on_leave_fullscreen(WebKitWebView*, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (self->callbacks_.on_fullscreen_changed) {
        self->callbacks_.on_fullscreen_changed(false);
    }
    return FALSE;
}

void WebView::on_close_requested(WebKitWebView*, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (self->callbacks_.on_close_requested) {
        self->callbacks_.on_close_requested();
    }
}

gboolean WebView::on_decide_policy(WebKitWebView*, WebKitPolicyDecision* decision,
                                   WebKitPolicyDecisionType type, gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    if (type == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        auto* nav_decision = WEBKIT_NAVIGATION_POLICY_DECISION(decision);
        WebKitNavigationAction* action = webkit_navigation_policy_decision_get_navigation_action(nav_decision);
        WebKitURIRequest* request = webkit_navigation_action_get_request(action);
        const char* target_uri = request ? webkit_uri_request_get_uri(request) : nullptr;
        if (target_uri && *target_uri && self->callbacks_.on_open_new_tab) {
            self->callbacks_.on_open_new_tab(target_uri);
        }
        webkit_policy_decision_ignore(decision);
        return TRUE;
    }

    if (type == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) {
        auto* resp_decision = WEBKIT_RESPONSE_POLICY_DECISION(decision);
        if (!webkit_response_policy_decision_is_mime_type_supported(resp_decision)) {
            webkit_policy_decision_download(decision);
            return TRUE;
        }
    }

    return FALSE;
}

void WebView::on_web_process_terminated(WebKitWebView*,
                                        WebKitWebProcessTerminationReason reason,
                                        gpointer user_data) {
    auto* self = static_cast<WebView*>(user_data);
    self->is_loading_ = false;
    self->progress_ = 0.0;

    std::string reason_text = "The web rendering process stopped unexpectedly.";
    if (reason == WEBKIT_WEB_PROCESS_EXCEEDED_MEMORY_LIMIT) {
        reason_text = "This page exceeded the memory limit on Raspberry Pi Zero 2 W.";
    } else if (reason == WEBKIT_WEB_PROCESS_CRASHED) {
        reason_text = "WebKitWebProcess crashed while rendering this page.";
    } else if (reason == WEBKIT_WEB_PROCESS_TERMINATED_BY_API) {
        reason_text = "The web process was terminated on request.";
    }

    std::fprintf(stderr, "[PiBrowse] web-process-terminated: %s\n", reason_text.c_str());
    if (self->callbacks_.on_process_terminated) {
        self->callbacks_.on_process_terminated(reason_text);
    }
}

}  // namespace pibrowse
