#pragma once

#include "web_view.hpp"

#include <gtk/gtk.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace pibrowse {

struct ActiveTabState {
    std::string title;
    std::string uri;
    bool can_go_back = false;
    bool can_go_forward = false;
    bool is_loading = false;
    bool has_webview = false;
    bool is_hibernated = false;
    bool is_playing_audio = false;
    double progress = 0.0;
    double zoom_level = 1.0;
    int live_tab_count = 0;
    int total_tab_count = 0;
};

struct Tab {
    int id = 0;
    std::string title = "New Tab";
    std::string last_uri;
    bool hibernated = false;
    std::int64_t last_active_sec = 0;

    GtkWidget* tab_widget = nullptr;
    GtkWidget* title_btn = nullptr;
    GtkWidget* title_label = nullptr;
    GtkWidget* close_btn = nullptr;

    GtkWidget* page_stack = nullptr;
    GtkWidget* blank_page = nullptr;
    GtkWidget* error_page = nullptr;
    GtkWidget* error_detail_label = nullptr;
    GtkWidget* error_reload_btn = nullptr;

    // Lazy-init: only instantiated when navigating to a URL or search query
    std::unique_ptr<WebView> web_view;
};

struct TabManagerCallbacks {
    std::function<void(const ActiveTabState&)> on_active_changed;
    std::function<void(const std::string& url)> on_hover_url;
    std::function<void(bool entering)> on_fullscreen_changed;
};

class TabManager {
public:
    TabManager(SharedWebContext& shared,
               GtkWidget* tab_strip,
               GtkWidget* content_stack,
               TabManagerCallbacks callbacks);
    ~TabManager();

    TabManager(const TabManager&) = delete;
    TabManager& operator=(const TabManager&) = delete;

    void open_tab(const std::string& initial_url = "", bool activate = true);
    void close_tab(int tab_id);
    void close_active_tab();
    void reopen_closed_tab();
    void activate_tab(int tab_id);
    void activate_tab_index(int zero_based_index);
    void activate_next_tab(int step);

    void navigate_active(const std::string& raw_input);
    void go_back();
    void go_forward();
    void reload_or_stop();
    void stop_loading();

    void adjust_zoom(double delta);
    void reset_zoom();

    void find_text(const std::string& query, bool backwards = false, bool case_sensitive = false);
    void find_next();
    void find_previous();
    void find_finish();

    // Hibernation controls to keep RAM well below 425 MiB on Pi Zero 2 W
    int hibernate_background_tabs();
    void run_auto_hibernate_tick(long mem_available_mb);

    int live_tab_count() const;
    int total_tab_count() const { return static_cast<int>(tabs_.size()); }

private:
    Tab* find_tab(int tab_id);
    Tab* active_tab();
    void ensure_webview(Tab& tab);
    void remove_webview(Tab& tab);
    void hibernate_tab(Tab& tab);
    void show_crash_page(Tab& tab, const std::string& reason);
    void update_tab_label(Tab& tab);
    void notify_active_state();
    static std::int64_t monotonic_sec();

    struct PendingCrashData {
        TabManager* manager = nullptr;
        int tab_id = 0;
        std::string reason;
    };
    static gboolean handle_crash_idle(gpointer user_data);

    struct PendingCloseData {
        TabManager* manager = nullptr;
        int tab_id = 0;
    };
    static gboolean handle_close_idle(gpointer user_data);

    struct TabButtonCtx {
        TabManager* manager = nullptr;
        int tab_id = 0;
    };
    static void on_tab_select_clicked(GtkButton* btn, gpointer user_data);
    static void on_tab_close_clicked(GtkButton* btn, gpointer user_data);
    static void on_error_reload_clicked(GtkButton* btn, gpointer user_data);
    static void on_tab_middle_click(GtkGestureClick* gesture, gint n_press, gdouble x, gdouble y, gpointer user_data);
    static void free_ctx(gpointer data, GClosure*);

    SharedWebContext& shared_;
    GtkWidget* tab_strip_ = nullptr;
    GtkWidget* content_stack_ = nullptr;
    TabManagerCallbacks callbacks_;

    std::vector<std::unique_ptr<Tab>> tabs_;
    std::vector<std::string> closed_urls_;
    int next_tab_id_ = 1;
    int active_tab_id_ = 0;
    bool alive_ = true;
};

}  // namespace pibrowse
