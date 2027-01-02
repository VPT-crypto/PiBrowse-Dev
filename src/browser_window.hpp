#pragma once

#include "tab_manager.hpp"

#include <gtk/gtk.h>

#include <memory>
#include <string>

namespace pibrowse {

// Main PiBrowse window: minimal Chrome + macOS chrome, full real-browser controls
class BrowserWindow {
public:
    BrowserWindow(GtkApplication* app, SharedWebContext& shared, const std::string& initial_url);
    ~BrowserWindow();

    BrowserWindow(const BrowserWindow&) = delete;
    BrowserWindow& operator=(const BrowserWindow&) = delete;

    void present();

private:
    void build_ui();
    void build_ram_popover();
    void build_downloads_popover();
    void build_menu_popover();
    void register_shortcuts();

    void sync_ui(const ActiveTabState& state);
    void rebuild_bookmarks_bar();
    void refresh_downloads_list();
    void refresh_ram_popover();
    void open_history_dialog();
    void open_bookmarks_dialog();
    void open_about_dialog();
    void toggle_find_bar(bool show);
    void toggle_fullscreen(bool force_state, bool state_value = false);
    void show_hover_url(const std::string& url);

    static gboolean on_monitor_tick(gpointer user_data);
    static void on_window_destroy(GtkWidget* widget, gpointer user_data);

    SharedWebContext& shared_;
    GtkWidget* window_ = nullptr;
    GtkWidget* tab_bar_handle_ = nullptr;
    GtkWidget* tab_strip_ = nullptr;
    GtkWidget* nav_bar_ = nullptr;
    GtkWidget* bookmarks_bar_ = nullptr;
    GtkWidget* back_btn_ = nullptr;
    GtkWidget* forward_btn_ = nullptr;
    GtkWidget* reload_btn_ = nullptr;
    GtkWidget* security_label_ = nullptr;
    GtkWidget* address_entry_ = nullptr;
    GtkWidget* bookmark_btn_ = nullptr;
    GtkWidget* shield_btn_ = nullptr;
    GtkWidget* ram_btn_ = nullptr;
    GtkWidget* ram_popover_ = nullptr;
    GtkWidget* ram_stats_label_ = nullptr;
    GtkWidget* ram_tabs_label_ = nullptr;
    GtkWidget* auto_hib_check_ = nullptr;
    GtkWidget* lite_yt_check_ = nullptr;
    GtkWidget* mobile_ua_check_ = nullptr;
    GtkWidget* search_dropdown_ = nullptr;

    GtkWidget* dl_btn_ = nullptr;
    GtkWidget* dl_popover_ = nullptr;
    GtkWidget* dl_list_box_ = nullptr;

    GtkWidget* menu_btn_ = nullptr;
    GtkWidget* menu_popover_ = nullptr;
    GtkWidget* menu_zoom_label_ = nullptr;
    GtkWidget* menu_bm_bar_check_ = nullptr;

    GtkWidget* progress_bar_ = nullptr;
    GtkWidget* find_bar_ = nullptr;
    GtkWidget* find_entry_ = nullptr;
    GtkWidget* find_case_check_ = nullptr;
    GtkWidget* content_stack_ = nullptr;
    GtkWidget* hover_pill_ = nullptr;

    std::unique_ptr<TabManager> tab_manager_;
    std::string current_uri_;
    std::string current_title_;
    bool is_fullscreen_ = false;
    bool updating_ui_ = false;
    guint monitor_timer_id_ = 0;
    int tick_counter_ = 0;
    std::shared_ptr<bool> alive_token_ = std::make_shared<bool>(true);
};

}  // namespace pibrowse
