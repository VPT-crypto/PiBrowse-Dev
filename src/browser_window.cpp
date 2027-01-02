#include "browser_window.hpp"

#include "url_utils.hpp"

#include <cstdio>
#include <ctime>
#include <string>

namespace pibrowse {
namespace {

void add_shortcut(GtkShortcutController* controller, const char* trigger_str,
                  GCallback cb, gpointer user_data) {
    GtkShortcutTrigger* trigger = gtk_shortcut_trigger_parse_string(trigger_str);
    GtkShortcutAction* action = gtk_callback_action_new(
        reinterpret_cast<GtkShortcutFunc>(cb), user_data, nullptr);
    GtkShortcut* shortcut = gtk_shortcut_new(trigger, action);
    gtk_shortcut_controller_add_shortcut(controller, shortcut);
}

void clear_box(GtkWidget* box) {
    while (GtkWidget* child = gtk_widget_get_first_child(box)) {
        gtk_box_remove(GTK_BOX(box), child);
    }
}

struct NavLinkCtx {
    TabManager* tabs = nullptr;
    GtkWidget* close_target = nullptr;
    bool is_popover = false;
    std::string url;
};

void free_nav_ctx(gpointer data, GClosure*) {
    delete static_cast<NavLinkCtx*>(data);
}

void on_nav_link_clicked(GtkButton*, gpointer user_data) {
    auto* ctx = static_cast<NavLinkCtx*>(user_data);
    if (!ctx || !ctx->tabs) {
        return;
    }
    ctx->tabs->navigate_active(ctx->url);
    if (ctx->close_target) {
        if (ctx->is_popover) {
            gtk_popover_popdown(GTK_POPOVER(ctx->close_target));
        } else {
            gtk_window_destroy(GTK_WINDOW(ctx->close_target));
        }
    }
}

struct RemoveBookmarkCtx {
    SharedWebContext* shared = nullptr;
    GtkWidget* list_box = nullptr;
    std::function<void()> on_changed;
    std::string url;
};

void free_rm_bm_ctx(gpointer data, GClosure*) {
    delete static_cast<RemoveBookmarkCtx*>(data);
}

struct CancelDlCtx {
    SharedWebContext* shared = nullptr;
    int id = 0;
};

void free_cancel_dl_ctx(gpointer data, GClosure*) {
    delete static_cast<CancelDlCtx*>(data);
}

void on_cancel_dl_clicked(GtkButton*, gpointer user_data) {
    auto* ctx = static_cast<CancelDlCtx*>(user_data);
    if (ctx && ctx->shared) {
        ctx->shared->cancel_download(ctx->id);
    }
}

std::string format_timestamp(std::int64_t ts) {
    if (ts <= 0) {
        return "";
    }
    std::time_t t = static_cast<std::time_t>(ts);
    char buf[32];
    if (std::strftime(buf, sizeof(buf), "%H:%M %d/%m", std::localtime(&t))) {
        return buf;
    }
    return "";
}

}  // namespace

BrowserWindow::BrowserWindow(GtkApplication* app,
                             SharedWebContext& shared,
                             const std::string& initial_url)
    : shared_(shared) {
    window_ = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window_), "PiBrowse");
    gtk_window_set_default_size(GTK_WINDOW(window_), 1000, 620);
    // Frameless window on X11/Openbox so the dark tab bar + macOS buttons sit cleanly at the top
    gtk_window_set_decorated(GTK_WINDOW(window_), FALSE);
    gtk_widget_add_css_class(window_, "pibrowse-window");

    build_ui();
    build_ram_popover();
    build_downloads_popover();
    build_menu_popover();
    register_shortcuts();
    rebuild_bookmarks_bar();

    shared_.set_downloads_changed_callback([this, token = alive_token_]() {
        if (*token) {
            refresh_downloads_list();
        }
    });

    g_signal_connect(window_, "destroy", G_CALLBACK(on_window_destroy), this);

    tab_manager_->open_tab(initial_url, true);

    // Lightweight 3s monitor tick reads /proc directly (no subprocess) and drives auto-hibernation
    monitor_timer_id_ = g_timeout_add_seconds(3, on_monitor_tick, this);
    on_monitor_tick(this);
}

BrowserWindow::~BrowserWindow() {
    *alive_token_ = false;
    shared_.set_downloads_changed_callback({});
    if (monitor_timer_id_ != 0) {
        g_source_remove(monitor_timer_id_);
        monitor_timer_id_ = 0;
    }
    tab_manager_.reset();
}

void BrowserWindow::present() {
    gtk_window_present(GTK_WINDOW(window_));
}

void BrowserWindow::build_ui() {
    GtkWidget* root_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_child(GTK_WINDOW(window_), root_box);

    // Draggable dark top tab bar
    tab_bar_handle_ = gtk_window_handle_new();
    gtk_box_append(GTK_BOX(root_box), tab_bar_handle_);

    GtkWidget* tab_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_add_css_class(tab_bar, "tab-bar");
    gtk_window_handle_set_child(GTK_WINDOW_HANDLE(tab_bar_handle_), tab_bar);

    // macOS-style window buttons (red, yellow, green)
    GtkWidget* win_controls = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 7);
    gtk_widget_add_css_class(win_controls, "win-controls");
    gtk_widget_set_valign(win_controls, GTK_ALIGN_CENTER);

    GtkWidget* close_btn = gtk_button_new();
    gtk_widget_add_css_class(close_btn, "win-btn");
    gtk_widget_add_css_class(close_btn, "win-close");
    gtk_widget_set_tooltip_text(close_btn, "Close window");
    g_signal_connect(close_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        gtk_window_close(GTK_WINDOW(static_cast<BrowserWindow*>(d)->window_));
    }), this);

    GtkWidget* min_btn = gtk_button_new();
    gtk_widget_add_css_class(min_btn, "win-btn");
    gtk_widget_add_css_class(min_btn, "win-minimize");
    gtk_widget_set_tooltip_text(min_btn, "Minimize");
    g_signal_connect(min_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        gtk_window_minimize(GTK_WINDOW(static_cast<BrowserWindow*>(d)->window_));
    }), this);

    GtkWidget* max_btn = gtk_button_new();
    gtk_widget_add_css_class(max_btn, "win-btn");
    gtk_widget_add_css_class(max_btn, "win-maximize");
    gtk_widget_set_tooltip_text(max_btn, "Maximize / Restore");
    g_signal_connect(max_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* w = GTK_WINDOW(static_cast<BrowserWindow*>(d)->window_);
        if (gtk_window_is_maximized(w)) gtk_window_unmaximize(w);
        else gtk_window_maximize(w);
    }), this);

    gtk_box_append(GTK_BOX(win_controls), close_btn);
    gtk_box_append(GTK_BOX(win_controls), min_btn);
    gtk_box_append(GTK_BOX(win_controls), max_btn);
    gtk_box_append(GTK_BOX(tab_bar), win_controls);

    // Horizontally scrollable dynamic tab strip
    GtkWidget* tab_scroll = gtk_scrolled_window_new();
    gtk_widget_add_css_class(tab_scroll, "tab-scroll");
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(tab_scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
    gtk_widget_set_hexpand(tab_scroll, FALSE);

    tab_strip_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
    gtk_widget_add_css_class(tab_strip_, "tab-strip");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(tab_scroll), tab_strip_);
    gtk_box_append(GTK_BOX(tab_bar), tab_scroll);

    GtkWidget* new_tab_btn = gtk_button_new_with_label("+");
    gtk_widget_add_css_class(new_tab_btn, "new-tab-btn");
    gtk_widget_set_tooltip_text(new_tab_btn, "New tab (Ctrl+T)");
    g_signal_connect(new_tab_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        self->tab_manager_->open_tab("", true);
        gtk_widget_grab_focus(self->address_entry_);
    }), this);
    gtk_box_append(GTK_BOX(tab_bar), new_tab_btn);

    GtkWidget* spacer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_hexpand(spacer, TRUE);
    gtk_box_append(GTK_BOX(tab_bar), spacer);

    // Navigation bar
    nav_bar_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_widget_add_css_class(nav_bar_, "nav-bar");
    gtk_box_append(GTK_BOX(root_box), nav_bar_);

    back_btn_ = gtk_button_new_with_label("←");
    gtk_widget_add_css_class(back_btn_, "nav-btn");
    gtk_widget_set_tooltip_text(back_btn_, "Back (Alt+Left)");
    gtk_widget_set_sensitive(back_btn_, FALSE);
    g_signal_connect(back_btn_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->go_back();
    }), this);

    forward_btn_ = gtk_button_new_with_label("→");
    gtk_widget_add_css_class(forward_btn_, "nav-btn");
    gtk_widget_set_tooltip_text(forward_btn_, "Forward (Alt+Right)");
    gtk_widget_set_sensitive(forward_btn_, FALSE);
    g_signal_connect(forward_btn_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->go_forward();
    }), this);

    reload_btn_ = gtk_button_new_with_label("↻");
    gtk_widget_add_css_class(reload_btn_, "nav-btn");
    gtk_widget_set_tooltip_text(reload_btn_, "Reload / Stop (Ctrl+R)");
    gtk_widget_set_sensitive(reload_btn_, FALSE);
    g_signal_connect(reload_btn_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->reload_or_stop();
    }), this);

    // Rounded address pill box containing security indicator + entry + bookmark star
    GtkWidget* url_pill = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_add_css_class(url_pill, "address-pill");
    gtk_widget_set_hexpand(url_pill, TRUE);

    security_label_ = gtk_label_new("○");
    gtk_widget_add_css_class(security_label_, "security-badge");
    gtk_widget_set_tooltip_text(security_label_, "New blank tab");

    address_entry_ = gtk_entry_new();
    gtk_widget_add_css_class(address_entry_, "address-entry");
    gtk_widget_set_hexpand(address_entry_, TRUE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(address_entry_), "Search or enter URL...");
    g_signal_connect(address_entry_, "activate", G_CALLBACK(+[](GtkEntry* entry, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        const char* text = gtk_editable_get_text(GTK_EDITABLE(entry));
        self->tab_manager_->navigate_active(text ? text : "");
    }), this);

    bookmark_btn_ = gtk_button_new_with_label("☆");
    gtk_widget_add_css_class(bookmark_btn_, "addr-icon-btn");
    gtk_widget_set_tooltip_text(bookmark_btn_, "Bookmark this page (Ctrl+D)");
    g_signal_connect(bookmark_btn_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        if (!self->current_uri_.empty()) {
            const bool added = self->shared_.storage().toggle_bookmark(
                self->current_title_, self->current_uri_);
            gtk_button_set_label(GTK_BUTTON(self->bookmark_btn_), added ? "★" : "☆");
            self->rebuild_bookmarks_bar();
        }
    }), this);

    gtk_box_append(GTK_BOX(url_pill), security_label_);
    gtk_box_append(GTK_BOX(url_pill), address_entry_);
    gtk_box_append(GTK_BOX(url_pill), bookmark_btn_);

    // Ad/tracker shield toggle
    shield_btn_ = gtk_button_new_with_label("🛡");
    gtk_widget_add_css_class(shield_btn_, "nav-btn");
    gtk_widget_add_css_class(shield_btn_, shared_.browser_settings().adblock_enabled ? "shield-on" : "shield-off");
    gtk_widget_set_tooltip_text(shield_btn_, "Ad/tracker shield (toggle and reload)");
    g_signal_connect(shield_btn_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        const bool next = !self->shared_.browser_settings().adblock_enabled;
        self->shared_.set_adblock_enabled(next);
        gtk_widget_remove_css_class(self->shield_btn_, next ? "shield-off" : "shield-on");
        gtk_widget_add_css_class(self->shield_btn_, next ? "shield-on" : "shield-off");
        gtk_widget_set_tooltip_text(self->shield_btn_, next ? "Shield: ON (click to disable)" : "Shield: OFF (click to enable)");
    }), this);

    // Live RAM / Optimizer popover button
    ram_btn_ = gtk_menu_button_new();
    gtk_menu_button_set_label(GTK_MENU_BUTTON(ram_btn_), "RAM");
    gtk_widget_add_css_class(ram_btn_, "ram-pill-btn");
    gtk_widget_set_tooltip_text(ram_btn_, "Memory saver & performance settings");

    // Downloads popover button
    dl_btn_ = gtk_menu_button_new();
    gtk_menu_button_set_label(GTK_MENU_BUTTON(dl_btn_), "↓");
    gtk_widget_add_css_class(dl_btn_, "nav-btn");
    gtk_widget_set_tooltip_text(dl_btn_, "Downloads (Ctrl+J)");

    // Main menu button
    menu_btn_ = gtk_menu_button_new();
    gtk_menu_button_set_label(GTK_MENU_BUTTON(menu_btn_), "☰");
    gtk_widget_add_css_class(menu_btn_, "nav-btn");
    gtk_widget_set_tooltip_text(menu_btn_, "Menu");

    gtk_box_append(GTK_BOX(nav_bar_), back_btn_);
    gtk_box_append(GTK_BOX(nav_bar_), forward_btn_);
    gtk_box_append(GTK_BOX(nav_bar_), reload_btn_);
    gtk_box_append(GTK_BOX(nav_bar_), url_pill);
    gtk_box_append(GTK_BOX(nav_bar_), shield_btn_);
    gtk_box_append(GTK_BOX(nav_bar_), ram_btn_);
    gtk_box_append(GTK_BOX(nav_bar_), dl_btn_);
    gtk_box_append(GTK_BOX(nav_bar_), menu_btn_);

    // Optional compact bookmarks bar (hidden by default so New Tab stays clean)
    bookmarks_bar_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_add_css_class(bookmarks_bar_, "bookmarks-bar");
    gtk_widget_set_visible(bookmarks_bar_, shared_.browser_settings().show_bookmarks_bar);
    gtk_box_append(GTK_BOX(root_box), bookmarks_bar_);

    // Thin 2px loading progress bar
    progress_bar_ = gtk_progress_bar_new();
    gtk_widget_add_css_class(progress_bar_, "load-progress");
    gtk_widget_set_visible(progress_bar_, FALSE);
    gtk_box_append(GTK_BOX(root_box), progress_bar_);

    // Collapsible find-in-page bar (Ctrl+F)
    find_bar_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_add_css_class(find_bar_, "find-bar");
    gtk_widget_set_visible(find_bar_, FALSE);

    find_entry_ = gtk_entry_new();
    gtk_widget_add_css_class(find_entry_, "find-entry");
    gtk_entry_set_placeholder_text(GTK_ENTRY(find_entry_), "Find in page...");
    gtk_widget_set_hexpand(find_entry_, TRUE);
    g_signal_connect(find_entry_, "changed", G_CALLBACK(+[](GtkEditable* ed, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        const bool cs = gtk_check_button_get_active(GTK_CHECK_BUTTON(self->find_case_check_));
        self->tab_manager_->find_text(gtk_editable_get_text(ed), false, cs);
    }), this);
    g_signal_connect(find_entry_, "activate", G_CALLBACK(+[](GtkEntry*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->find_next();
    }), this);

    find_case_check_ = gtk_check_button_new_with_label("Aa");
    gtk_widget_add_css_class(find_case_check_, "find-case");
    g_signal_connect(find_case_check_, "toggled", G_CALLBACK(+[](GtkCheckButton* cb, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        self->tab_manager_->find_text(
            gtk_editable_get_text(GTK_EDITABLE(self->find_entry_)),
            false,
            gtk_check_button_get_active(cb));
    }), this);

    GtkWidget* find_prev_btn = gtk_button_new_with_label("↑");
    gtk_widget_add_css_class(find_prev_btn, "nav-btn");
    g_signal_connect(find_prev_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->find_previous();
    }), this);

    GtkWidget* find_next_btn = gtk_button_new_with_label("↓");
    gtk_widget_add_css_class(find_next_btn, "nav-btn");
    g_signal_connect(find_next_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->find_next();
    }), this);

    GtkWidget* find_close_btn = gtk_button_new_with_label("×");
    gtk_widget_add_css_class(find_close_btn, "nav-btn");
    g_signal_connect(find_close_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->toggle_find_bar(false);
    }), this);

    gtk_box_append(GTK_BOX(find_bar_), find_entry_);
    gtk_box_append(GTK_BOX(find_bar_), find_case_check_);
    gtk_box_append(GTK_BOX(find_bar_), find_prev_btn);
    gtk_box_append(GTK_BOX(find_bar_), find_next_btn);
    gtk_box_append(GTK_BOX(find_bar_), find_close_btn);
    gtk_box_append(GTK_BOX(root_box), find_bar_);

    // Overlay holding the web content + subtle hover URL status pill
    GtkWidget* overlay = gtk_overlay_new();
    gtk_widget_set_vexpand(overlay, TRUE);
    gtk_widget_set_hexpand(overlay, TRUE);
    gtk_box_append(GTK_BOX(root_box), overlay);

    content_stack_ = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(content_stack_), GTK_STACK_TRANSITION_TYPE_NONE);
    gtk_widget_add_css_class(content_stack_, "content-area");
    gtk_widget_set_vexpand(content_stack_, TRUE);
    gtk_widget_set_hexpand(content_stack_, TRUE);
    gtk_overlay_set_child(GTK_OVERLAY(overlay), content_stack_);

    hover_pill_ = gtk_label_new("");
    gtk_widget_add_css_class(hover_pill_, "hover-pill");
    gtk_widget_set_halign(hover_pill_, GTK_ALIGN_START);
    gtk_widget_set_valign(hover_pill_, GTK_ALIGN_END);
    gtk_label_set_ellipsize(GTK_LABEL(hover_pill_), PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_max_width_chars(GTK_LABEL(hover_pill_), 70);
    gtk_widget_set_can_target(hover_pill_, FALSE);
    gtk_widget_set_visible(hover_pill_, FALSE);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), hover_pill_);

    TabManagerCallbacks cbs;
    cbs.on_active_changed = [this](const ActiveTabState& state) { sync_ui(state); };
    cbs.on_hover_url = [this](const std::string& url) { show_hover_url(url); };
    cbs.on_fullscreen_changed = [this](bool entering) {
        toggle_fullscreen(true, entering);
    };
    tab_manager_ = std::make_unique<TabManager>(shared_, tab_strip_, content_stack_, std::move(cbs));
}

void BrowserWindow::build_ram_popover() {
    ram_popover_ = gtk_popover_new();
    gtk_widget_add_css_class(ram_popover_, "pb-popover");

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(box, "popover-box");

    GtkWidget* header = gtk_label_new("Performance & Memory Saver");
    gtk_widget_add_css_class(header, "popover-title");
    gtk_widget_set_halign(header, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(box), header);

    ram_stats_label_ = gtk_label_new("System free: -- MB");
    gtk_widget_set_halign(ram_stats_label_, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(box), ram_stats_label_);

    ram_tabs_label_ = gtk_label_new("Live web tabs: 0 / 0");
    gtk_widget_set_halign(ram_tabs_label_, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(box), ram_tabs_label_);

    gtk_box_append(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));

    GtkWidget* sleep_btn = gtk_button_new_with_label("Hibernate background tabs");
    gtk_widget_add_css_class(sleep_btn, "popover-btn");
    g_signal_connect(sleep_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        self->tab_manager_->hibernate_background_tabs();
        self->refresh_ram_popover();
    }), this);
    gtk_box_append(GTK_BOX(box), sleep_btn);

    GtkWidget* purge_btn = gtk_button_new_with_label("Clear memory cache");
    gtk_widget_add_css_class(purge_btn, "popover-btn");
    g_signal_connect(purge_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        auto token = self->alive_token_;
        self->shared_.clear_memory_cache([self, token](bool) {
            if (*token) {
                self->refresh_ram_popover();
            }
        });
    }), this);
    gtk_box_append(GTK_BOX(box), purge_btn);

    gtk_box_append(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));

    auto_hib_check_ = gtk_check_button_new_with_label("Auto-hibernate idle tabs");
    gtk_check_button_set_active(GTK_CHECK_BUTTON(auto_hib_check_), shared_.browser_settings().auto_hibernate);
    g_signal_connect(auto_hib_check_, "toggled", G_CALLBACK(+[](GtkCheckButton* cb, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        if (self->updating_ui_) return;
        self->shared_.browser_settings().auto_hibernate = gtk_check_button_get_active(cb);
        self->shared_.save_settings();
    }), this);
    gtk_box_append(GTK_BOX(box), auto_hib_check_);

    lite_yt_check_ = gtk_check_button_new_with_label("Lite YouTube (m.youtube.com)");
    gtk_check_button_set_active(GTK_CHECK_BUTTON(lite_yt_check_), shared_.browser_settings().lite_youtube);
    g_signal_connect(lite_yt_check_, "toggled", G_CALLBACK(+[](GtkCheckButton* cb, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        if (self->updating_ui_) return;
        self->shared_.browser_settings().lite_youtube = gtk_check_button_get_active(cb);
        self->shared_.save_settings();
    }), this);
    gtk_box_append(GTK_BOX(box), lite_yt_check_);

    mobile_ua_check_ = gtk_check_button_new_with_label("Mobile User-Agent (lighter sites)");
    gtk_check_button_set_active(GTK_CHECK_BUTTON(mobile_ua_check_), shared_.browser_settings().mobile_ua);
    g_signal_connect(mobile_ua_check_, "toggled", G_CALLBACK(+[](GtkCheckButton* cb, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        if (self->updating_ui_) return;
        self->shared_.set_mobile_ua_enabled(gtk_check_button_get_active(cb));
    }), this);
    gtk_box_append(GTK_BOX(box), mobile_ua_check_);

    GtkWidget* se_label = gtk_label_new("Search engine:");
    gtk_widget_set_halign(se_label, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(box), se_label);

    static const char* const kEngines[] = {
        "DuckDuckGo Lite (HTML)",
        "DuckDuckGo",
        "Google",
        "Brave Search",
        "Wikipedia",
        nullptr,
    };
    search_dropdown_ = gtk_drop_down_new_from_strings(kEngines);
    gtk_drop_down_set_selected(
        GTK_DROP_DOWN(search_dropdown_),
        static_cast<guint>(shared_.browser_settings().search_engine));
    g_signal_connect(search_dropdown_, "notify::selected", G_CALLBACK(+[](GObject* obj, GParamSpec*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        if (self->updating_ui_) return;
        const guint idx = gtk_drop_down_get_selected(GTK_DROP_DOWN(obj));
        if (idx <= 4) {
            self->shared_.browser_settings().search_engine = static_cast<SearchEngine>(idx);
            self->shared_.save_settings();
        }
    }), this);
    gtk_box_append(GTK_BOX(box), search_dropdown_);

    gtk_popover_set_child(GTK_POPOVER(ram_popover_), box);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(ram_btn_), ram_popover_);
    g_signal_connect(ram_popover_, "show", G_CALLBACK(+[](GtkWidget*, gpointer d) {
        static_cast<BrowserWindow*>(d)->refresh_ram_popover();
    }), this);
}

void BrowserWindow::build_downloads_popover() {
    dl_popover_ = gtk_popover_new();
    gtk_widget_add_css_class(dl_popover_, "pb-popover");

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(box, "popover-box");

    GtkWidget* top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget* header = gtk_label_new("Downloads");
    gtk_widget_add_css_class(header, "popover-title");
    gtk_widget_set_hexpand(header, TRUE);
    gtk_widget_set_halign(header, GTK_ALIGN_START);

    GtkWidget* clear_btn = gtk_button_new_with_label("Clear done");
    gtk_widget_add_css_class(clear_btn, "popover-btn-small");
    g_signal_connect(clear_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->shared_.clear_finished_downloads();
    }), this);

    gtk_box_append(GTK_BOX(top), header);
    gtk_box_append(GTK_BOX(top), clear_btn);
    gtk_box_append(GTK_BOX(box), top);

    dl_list_box_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(box), dl_list_box_);

    gtk_popover_set_child(GTK_POPOVER(dl_popover_), box);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(dl_btn_), dl_popover_);
    g_signal_connect(dl_popover_, "show", G_CALLBACK(+[](GtkWidget*, gpointer d) {
        static_cast<BrowserWindow*>(d)->refresh_downloads_list();
    }), this);
    refresh_downloads_list();
}

void BrowserWindow::build_menu_popover() {
    menu_popover_ = gtk_popover_new();
    gtk_widget_add_css_class(menu_popover_, "pb-popover");

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_add_css_class(box, "popover-box");

    auto add_item = [this, box](const char* label, GCallback cb) {
        GtkWidget* btn = gtk_button_new_with_label(label);
        if (GtkWidget* child = gtk_button_get_child(GTK_BUTTON(btn))) {
            gtk_widget_set_halign(child, GTK_ALIGN_START);
        }
        gtk_widget_add_css_class(btn, "menu-item-btn");
        gtk_widget_set_halign(btn, GTK_ALIGN_FILL);
        g_signal_connect(btn, "clicked", cb, this);
        gtk_box_append(GTK_BOX(box), btn);
    };

    add_item("New Tab (Ctrl+T)", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->tab_manager_->open_tab("", true);
        gtk_widget_grab_focus(self->address_entry_);
    }));

    add_item("Reopen Closed Tab (Ctrl+Shift+T)", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->tab_manager_->reopen_closed_tab();
    }));

    add_item("Find in Page (Ctrl+F)", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->toggle_find_bar(true);
    }));

    // Compact Zoom row
    GtkWidget* zoom_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget* z_out = gtk_button_new_with_label("−");
    gtk_widget_add_css_class(z_out, "popover-btn-small");
    g_signal_connect(z_out, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->adjust_zoom(-0.1);
    }), this);

    menu_zoom_label_ = gtk_button_new_with_label("100%");
    gtk_widget_add_css_class(menu_zoom_label_, "popover-btn-small");
    gtk_widget_set_hexpand(menu_zoom_label_, TRUE);
    g_signal_connect(menu_zoom_label_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->reset_zoom();
    }), this);

    GtkWidget* z_in = gtk_button_new_with_label("+");
    gtk_widget_add_css_class(z_in, "popover-btn-small");
    g_signal_connect(z_in, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        static_cast<BrowserWindow*>(d)->tab_manager_->adjust_zoom(0.1);
    }), this);

    gtk_box_append(GTK_BOX(zoom_row), z_out);
    gtk_box_append(GTK_BOX(zoom_row), menu_zoom_label_);
    gtk_box_append(GTK_BOX(zoom_row), z_in);
    gtk_box_append(GTK_BOX(box), zoom_row);

    gtk_box_append(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));

    menu_bm_bar_check_ = gtk_check_button_new_with_label("Show Bookmarks Bar");
    gtk_check_button_set_active(GTK_CHECK_BUTTON(menu_bm_bar_check_), shared_.browser_settings().show_bookmarks_bar);
    g_signal_connect(menu_bm_bar_check_, "toggled", G_CALLBACK(+[](GtkCheckButton* cb, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        if (self->updating_ui_) return;
        const bool show = gtk_check_button_get_active(cb);
        self->shared_.browser_settings().show_bookmarks_bar = show;
        self->shared_.save_settings();
        gtk_widget_set_visible(self->bookmarks_bar_, show && !self->is_fullscreen_);
    }), this);
    gtk_box_append(GTK_BOX(box), menu_bm_bar_check_);

    add_item("Bookmarks Manager", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->open_bookmarks_dialog();
    }));

    add_item("History (Ctrl+H)", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->open_history_dialog();
    }));

    add_item("Fullscreen (F11)", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->toggle_fullscreen(false);
    }));

    gtk_box_append(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));

    add_item("Clear Disk & Memory Cache", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->shared_.clear_disk_cache({});
    }));

    add_item("About PiBrowse", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_popover_popdown(GTK_POPOVER(self->menu_popover_));
        self->open_about_dialog();
    }));

    gtk_popover_set_child(GTK_POPOVER(menu_popover_), box);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(menu_btn_), menu_popover_);
}

void BrowserWindow::register_shortcuts() {
    auto* ctrl = GTK_SHORTCUT_CONTROLLER(gtk_shortcut_controller_new());
    gtk_shortcut_controller_set_scope(ctrl, GTK_SHORTCUT_SCOPE_MANAGED);

    auto bind = [ctrl, this](const char* keys, GCallback fn) {
        add_shortcut(ctrl, keys, fn, this);
    };

    bind("<Control>t", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        auto* self = static_cast<BrowserWindow*>(d);
        self->tab_manager_->open_tab("", true);
        gtk_widget_grab_focus(self->address_entry_);
        return TRUE;
    }));
    bind("<Control><Shift>t", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->reopen_closed_tab();
        return TRUE;
    }));
    bind("<Control>w", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->close_active_tab();
        return TRUE;
    }));
    bind("<Control>l", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        auto* self = static_cast<BrowserWindow*>(d);
        gtk_widget_grab_focus(self->address_entry_);
        gtk_editable_select_region(GTK_EDITABLE(self->address_entry_), 0, -1);
        return TRUE;
    }));
    bind("<Control>r", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->reload_or_stop();
        return TRUE;
    }));
    bind("F5", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->reload_or_stop();
        return TRUE;
    }));
    bind("Escape", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        auto* self = static_cast<BrowserWindow*>(d);
        if (gtk_widget_get_visible(self->find_bar_)) {
            self->toggle_find_bar(false);
        } else {
            self->tab_manager_->stop_loading();
        }
        return TRUE;
    }));
    bind("<Control>f", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->toggle_find_bar(true);
        return TRUE;
    }));
    bind("<Control>d", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        auto* self = static_cast<BrowserWindow*>(d);
        if (!self->current_uri_.empty()) {
            const bool added = self->shared_.storage().toggle_bookmark(
                self->current_title_, self->current_uri_);
            gtk_button_set_label(GTK_BUTTON(self->bookmark_btn_), added ? "★" : "☆");
            self->rebuild_bookmarks_bar();
        }
        return TRUE;
    }));
    bind("<Control>h", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->open_history_dialog();
        return TRUE;
    }));
    bind("<Control>j", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        gtk_menu_button_popup(GTK_MENU_BUTTON(static_cast<BrowserWindow*>(d)->dl_btn_));
        return TRUE;
    }));
    bind("<Control><Shift>b", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        auto* self = static_cast<BrowserWindow*>(d);
        const bool show = !self->shared_.browser_settings().show_bookmarks_bar;
        self->shared_.browser_settings().show_bookmarks_bar = show;
        self->shared_.save_settings();
        self->updating_ui_ = true;
        gtk_check_button_set_active(GTK_CHECK_BUTTON(self->menu_bm_bar_check_), show);
        self->updating_ui_ = false;
        gtk_widget_set_visible(self->bookmarks_bar_, show && !self->is_fullscreen_);
        return TRUE;
    }));
    bind("<Control>equal", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->adjust_zoom(0.1);
        return TRUE;
    }));
    bind("<Control>plus", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->adjust_zoom(0.1);
        return TRUE;
    }));
    bind("<Control>minus", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->adjust_zoom(-0.1);
        return TRUE;
    }));
    bind("<Control>0", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->reset_zoom();
        return TRUE;
    }));
    bind("F11", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->toggle_fullscreen(false);
        return TRUE;
    }));
    bind("<Alt>Left", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->go_back();
        return TRUE;
    }));
    bind("<Alt>Right", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->go_forward();
        return TRUE;
    }));
    bind("<Control>Tab", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->activate_next_tab(1);
        return TRUE;
    }));
    bind("<Control><Shift>Tab", G_CALLBACK(+[](GtkWidget*, GVariant*, gpointer d) -> gboolean {
        static_cast<BrowserWindow*>(d)->tab_manager_->activate_next_tab(-1);
        return TRUE;
    }));

    // Ctrl+1..9 tab switching
    static const char* const kDigits[9] = {
        "<Control>1", "<Control>2", "<Control>3", "<Control>4", "<Control>5",
        "<Control>6", "<Control>7", "<Control>8", "<Control>9",
    };
    for (int i = 0; i < 9; ++i) {
        GtkShortcutTrigger* trigger = gtk_shortcut_trigger_parse_string(kDigits[i]);
        auto* ctx = new std::pair<BrowserWindow*, int>(this, i);
        GtkShortcutAction* action = gtk_callback_action_new(
            [](GtkWidget*, GVariant*, gpointer d) -> gboolean {
                auto* pair = static_cast<std::pair<BrowserWindow*, int>*>(d);
                pair->first->tab_manager_->activate_tab_index(pair->second);
                return TRUE;
            },
            ctx,
            [](gpointer d) { delete static_cast<std::pair<BrowserWindow*, int>*>(d); });
        gtk_shortcut_controller_add_shortcut(ctrl, gtk_shortcut_new(trigger, action));
    }

    gtk_widget_add_controller(window_, GTK_EVENT_CONTROLLER(ctrl));
}

void BrowserWindow::sync_ui(const ActiveTabState& state) {
    current_uri_ = state.uri;
    current_title_ = state.title;

    if (!gtk_widget_has_focus(address_entry_)) {
        const char* existing = gtk_editable_get_text(GTK_EDITABLE(address_entry_));
        if (!existing || state.uri != existing) {
            gtk_editable_set_text(GTK_EDITABLE(address_entry_), state.uri.c_str());
        }
    }

    if (state.uri.empty()) {
        gtk_label_set_text(GTK_LABEL(security_label_), "○");
        gtk_widget_set_tooltip_text(security_label_, "Blank new tab");
    } else if (is_https_url(state.uri)) {
        gtk_label_set_text(GTK_LABEL(security_label_), "🔒");
        gtk_widget_set_tooltip_text(security_label_, "HTTPS connection");
    } else {
        gtk_label_set_text(GTK_LABEL(security_label_), "ⓘ");
        gtk_widget_set_tooltip_text(security_label_, "Non-HTTPS connection");
    }

    const bool saved = !state.uri.empty() && shared_.storage().is_bookmarked(state.uri);
    gtk_button_set_label(GTK_BUTTON(bookmark_btn_), saved ? "★" : "☆");
    gtk_widget_set_sensitive(bookmark_btn_, !state.uri.empty());

    gtk_widget_set_sensitive(back_btn_, state.can_go_back);
    gtk_widget_set_sensitive(forward_btn_, state.can_go_forward);
    gtk_widget_set_sensitive(reload_btn_, state.has_webview);
    gtk_button_set_label(GTK_BUTTON(reload_btn_), state.is_loading ? "✕" : "↻");

    char zoom_buf[16];
    std::snprintf(zoom_buf, sizeof(zoom_buf), "%d%%", static_cast<int>(state.zoom_level * 100.0 + 0.5));
    gtk_button_set_label(GTK_BUTTON(menu_zoom_label_), zoom_buf);

    if (state.is_loading && state.progress > 0.0 && state.progress < 1.0) {
        gtk_widget_set_visible(progress_bar_, TRUE);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress_bar_), state.progress);
    } else {
        gtk_widget_set_visible(progress_bar_, FALSE);
    }

    const std::string win_title = state.title.empty() ? "PiBrowse" : (state.title + " — PiBrowse");
    gtk_window_set_title(GTK_WINDOW(window_), win_title.c_str());
}

void BrowserWindow::rebuild_bookmarks_bar() {
    clear_box(bookmarks_bar_);
    const auto& list = shared_.storage().bookmarks();
    if (list.empty()) {
        GtkWidget* hint = gtk_label_new("No bookmarks yet — press Ctrl+D or ☆ to save a page");
        gtk_widget_add_css_class(hint, "bm-empty");
        gtk_box_append(GTK_BOX(bookmarks_bar_), hint);
        return;
    }
    const size_t limit = list.size() > 10 ? 10 : list.size();
    for (size_t i = 0; i < limit; ++i) {
        const auto& b = list[i];
        GtkWidget* btn = gtk_button_new_with_label(b.title.empty() ? extract_host(b.url).c_str() : b.title.c_str());
        gtk_widget_add_css_class(btn, "bm-chip");
        gtk_widget_set_tooltip_text(btn, b.url.c_str());
        g_signal_connect_data(btn, "clicked",
                              G_CALLBACK(on_nav_link_clicked),
                              new NavLinkCtx{tab_manager_.get(), nullptr, false, b.url},
                              free_nav_ctx, G_CONNECT_DEFAULT);
        gtk_box_append(GTK_BOX(bookmarks_bar_), btn);
    }
}

void BrowserWindow::refresh_downloads_list() {
    clear_box(dl_list_box_);
    const auto& items = shared_.downloads();
    if (items.empty()) {
        GtkWidget* empty = gtk_label_new("No downloads yet.");
        gtk_widget_add_css_class(empty, "muted-label");
        gtk_widget_set_halign(empty, GTK_ALIGN_START);
        gtk_box_append(GTK_BOX(dl_list_box_), empty);
        return;
    }

    for (const auto& d : items) {
        GtkWidget* row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        GtkWidget* info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        gtk_widget_set_hexpand(info, TRUE);

        GtkWidget* name = gtk_label_new(d->filename.empty() ? d->url.c_str() : d->filename.c_str());
        gtk_label_set_ellipsize(GTK_LABEL(name), PANGO_ELLIPSIZE_MIDDLE);
        gtk_label_set_max_width_chars(GTK_LABEL(name), 30);
        gtk_widget_set_halign(name, GTK_ALIGN_START);

        char status_buf[128];
        if (d->finished) {
            std::snprintf(status_buf, sizeof(status_buf), "Saved to %s", d->dest_path.c_str());
        } else if (d->failed) {
            std::snprintf(status_buf, sizeof(status_buf), "Failed: %s", d->error.c_str());
        } else {
            std::snprintf(status_buf, sizeof(status_buf), "Downloading... %d%%",
                          static_cast<int>(d->progress * 100.0 + 0.5));
        }
        GtkWidget* sub = gtk_label_new(status_buf);
        gtk_widget_add_css_class(sub, "muted-label");
        gtk_label_set_ellipsize(GTK_LABEL(sub), PANGO_ELLIPSIZE_START);
        gtk_label_set_max_width_chars(GTK_LABEL(sub), 36);
        gtk_widget_set_halign(sub, GTK_ALIGN_START);

        gtk_box_append(GTK_BOX(info), name);
        gtk_box_append(GTK_BOX(info), sub);
        gtk_box_append(GTK_BOX(row), info);

        if (!d->finished && !d->failed) {
            GtkWidget* cancel_btn = gtk_button_new_with_label("×");
            gtk_widget_add_css_class(cancel_btn, "popover-btn-small");
            g_signal_connect_data(cancel_btn, "clicked",
                                  G_CALLBACK(on_cancel_dl_clicked),
                                  new CancelDlCtx{&shared_, d->id},
                                  free_cancel_dl_ctx, G_CONNECT_DEFAULT);
            gtk_box_append(GTK_BOX(row), cancel_btn);
        }
        gtk_box_append(GTK_BOX(dl_list_box_), row);
    }
}

void BrowserWindow::refresh_ram_popover() {
    const SystemMemoryStats stats = read_system_memory_stats();
    char buf[128];
    std::snprintf(buf, sizeof(buf), "System free: %ld / %ld MB (UI RSS: %ld MB)",
                  stats.available_mb, stats.total_mb, stats.app_rss_mb);
    gtk_label_set_text(GTK_LABEL(ram_stats_label_), buf);

    std::snprintf(buf, sizeof(buf), "Live web tabs: %d / %d",
                  tab_manager_->live_tab_count(), tab_manager_->total_tab_count());
    gtk_label_set_text(GTK_LABEL(ram_tabs_label_), buf);

    updating_ui_ = true;
    gtk_check_button_set_active(GTK_CHECK_BUTTON(auto_hib_check_), shared_.browser_settings().auto_hibernate);
    gtk_check_button_set_active(GTK_CHECK_BUTTON(lite_yt_check_), shared_.browser_settings().lite_youtube);
    gtk_check_button_set_active(GTK_CHECK_BUTTON(mobile_ua_check_), shared_.browser_settings().mobile_ua);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(search_dropdown_),
                               static_cast<guint>(shared_.browser_settings().search_engine));
    updating_ui_ = false;
}

void BrowserWindow::open_history_dialog() {
    GtkWidget* dlg = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(dlg), "History — PiBrowse");
    gtk_window_set_transient_for(GTK_WINDOW(dlg), GTK_WINDOW(window_));
    gtk_window_set_default_size(GTK_WINDOW(dlg), 540, 420);

    GtkWidget* root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(root, "dialog-root");
    gtk_window_set_child(GTK_WINDOW(dlg), root);

    GtkWidget* top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget* title = gtk_label_new("Browsing History");
    gtk_widget_add_css_class(title, "popover-title");
    gtk_widget_set_hexpand(title, TRUE);
    gtk_widget_set_halign(title, GTK_ALIGN_START);

    GtkWidget* clear_btn = gtk_button_new_with_label("Clear All");
    gtk_widget_add_css_class(clear_btn, "popover-btn-small");
    gtk_box_append(GTK_BOX(top), title);
    gtk_box_append(GTK_BOX(top), clear_btn);
    gtk_box_append(GTK_BOX(root), top);

    GtkWidget* scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget* list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), list);
    gtk_box_append(GTK_BOX(root), scroll);

    const auto& hist = shared_.storage().history();
    if (hist.empty()) {
        GtkWidget* empty = gtk_label_new("No browsing history yet.");
        gtk_widget_add_css_class(empty, "muted-label");
        gtk_box_append(GTK_BOX(list), empty);
    } else {
        for (const auto& h : hist) {
            std::string label = format_timestamp(h.timestamp) + "  " +
                                (h.title.empty() ? h.url : h.title);
            GtkWidget* btn = gtk_button_new_with_label(label.c_str());
            gtk_widget_add_css_class(btn, "menu-item-btn");
            gtk_widget_set_tooltip_text(btn, h.url.c_str());
            g_signal_connect_data(btn, "clicked",
                                  G_CALLBACK(on_nav_link_clicked),
                                  new NavLinkCtx{tab_manager_.get(), dlg, false, h.url},
                                  free_nav_ctx, G_CONNECT_DEFAULT);
            gtk_box_append(GTK_BOX(list), btn);
        }
    }

    auto* clear_ctx = new std::pair<SharedWebContext*, GtkWidget*>(&shared_, list);
    g_signal_connect_data(clear_btn, "clicked",
                          G_CALLBACK(+[](GtkButton*, gpointer d) {
                              auto* p = static_cast<std::pair<SharedWebContext*, GtkWidget*>*>(d);
                              p->first->storage().clear_history();
                              clear_box(p->second);
                              GtkWidget* empty = gtk_label_new("History cleared.");
                              gtk_widget_add_css_class(empty, "muted-label");
                              gtk_box_append(GTK_BOX(p->second), empty);
                          }),
                          clear_ctx,
                          [](gpointer d, GClosure*) { delete static_cast<std::pair<SharedWebContext*, GtkWidget*>*>(d); },
                          G_CONNECT_DEFAULT);

    gtk_window_present(GTK_WINDOW(dlg));
}

void BrowserWindow::open_bookmarks_dialog() {
    GtkWidget* dlg = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(dlg), "Bookmarks — PiBrowse");
    gtk_window_set_transient_for(GTK_WINDOW(dlg), GTK_WINDOW(window_));
    gtk_window_set_default_size(GTK_WINDOW(dlg), 540, 420);

    GtkWidget* root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(root, "dialog-root");
    gtk_window_set_child(GTK_WINDOW(dlg), root);

    GtkWidget* title = gtk_label_new("Saved Bookmarks");
    gtk_widget_add_css_class(title, "popover-title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(root), title);

    GtkWidget* scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget* list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), list);
    gtk_box_append(GTK_BOX(root), scroll);

    const auto& bms = shared_.storage().bookmarks();
    if (bms.empty()) {
        GtkWidget* empty = gtk_label_new("No bookmarks saved yet.");
        gtk_widget_add_css_class(empty, "muted-label");
        gtk_box_append(GTK_BOX(list), empty);
    } else {
        for (const auto& b : bms) {
            GtkWidget* row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
            GtkWidget* open_btn = gtk_button_new_with_label(b.title.empty() ? b.url.c_str() : b.title.c_str());
            gtk_widget_add_css_class(open_btn, "menu-item-btn");
            gtk_widget_set_hexpand(open_btn, TRUE);
            gtk_widget_set_tooltip_text(open_btn, b.url.c_str());
            g_signal_connect_data(open_btn, "clicked",
                                  G_CALLBACK(on_nav_link_clicked),
                                  new NavLinkCtx{tab_manager_.get(), dlg, false, b.url},
                                  free_nav_ctx, G_CONNECT_DEFAULT);

            GtkWidget* rm_btn = gtk_button_new_with_label("×");
            gtk_widget_add_css_class(rm_btn, "popover-btn-small");
            auto* rm_ctx = new RemoveBookmarkCtx{&shared_, row, [this, token = alive_token_]() {
                if (*token) rebuild_bookmarks_bar();
            }, b.url};
            g_signal_connect_data(rm_btn, "clicked",
                                  G_CALLBACK(+[](GtkButton*, gpointer d) {
                                      auto* ctx = static_cast<RemoveBookmarkCtx*>(d);
                                      ctx->shared->storage().remove_bookmark(ctx->url);
                                      gtk_widget_set_visible(ctx->list_box, FALSE);
                                      if (ctx->on_changed) ctx->on_changed();
                                  }),
                                  rm_ctx, free_rm_bm_ctx, G_CONNECT_DEFAULT);

            gtk_box_append(GTK_BOX(row), open_btn);
            gtk_box_append(GTK_BOX(row), rm_btn);
            gtk_box_append(GTK_BOX(list), row);
        }
    }

    gtk_window_present(GTK_WINDOW(dlg));
}

void BrowserWindow::open_about_dialog() {
    GtkWidget* dlg = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(dlg), "About PiBrowse");
    gtk_window_set_transient_for(GTK_WINDOW(dlg), GTK_WINDOW(window_));
    gtk_window_set_default_size(GTK_WINDOW(dlg), 380, 200);

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(box, "dialog-root");
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget* name = gtk_label_new("PiBrowse 1.0.0");
    gtk_widget_add_css_class(name, "popover-title");
    GtkWidget* desc = gtk_label_new(
        "Lightweight GTK4 + WebKitGTK 6.0 web browser\n"
        "tuned for Raspberry Pi Zero 2 W (512 MB RAM, armhf).\n"
        "Includes memory pressure caps, auto tab hibernation,\n"
        "native ad/tracker shield, HTML5/MSE video & downloads.");
    gtk_label_set_justify(GTK_LABEL(desc), GTK_JUSTIFY_CENTER);
    GtkWidget* ok_btn = gtk_button_new_with_label("Close");
    gtk_widget_add_css_class(ok_btn, "popover-btn");
    gtk_widget_set_halign(ok_btn, GTK_ALIGN_CENTER);
    g_signal_connect(ok_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        gtk_window_destroy(GTK_WINDOW(d));
    }), dlg);

    gtk_box_append(GTK_BOX(box), name);
    gtk_box_append(GTK_BOX(box), desc);
    gtk_box_append(GTK_BOX(box), ok_btn);
    gtk_window_set_child(GTK_WINDOW(dlg), box);
    gtk_window_present(GTK_WINDOW(dlg));
}

void BrowserWindow::toggle_find_bar(bool show) {
    gtk_widget_set_visible(find_bar_, show);
    if (show) {
        gtk_widget_grab_focus(find_entry_);
        gtk_editable_select_region(GTK_EDITABLE(find_entry_), 0, -1);
    } else {
        tab_manager_->find_finish();
    }
}

void BrowserWindow::toggle_fullscreen(bool force_state, bool state_value) {
    const bool next = force_state ? state_value : !is_fullscreen_;
    is_fullscreen_ = next;
    if (next) {
        gtk_window_fullscreen(GTK_WINDOW(window_));
        gtk_widget_set_visible(tab_bar_handle_, FALSE);
        gtk_widget_set_visible(nav_bar_, FALSE);
        gtk_widget_set_visible(bookmarks_bar_, FALSE);
        gtk_widget_set_visible(find_bar_, FALSE);
    } else {
        gtk_window_unfullscreen(GTK_WINDOW(window_));
        gtk_widget_set_visible(tab_bar_handle_, TRUE);
        gtk_widget_set_visible(nav_bar_, TRUE);
        gtk_widget_set_visible(bookmarks_bar_, shared_.browser_settings().show_bookmarks_bar);
    }
}

void BrowserWindow::show_hover_url(const std::string& url) {
    if (url.empty()) {
        gtk_widget_set_visible(hover_pill_, FALSE);
    } else {
        gtk_label_set_text(GTK_LABEL(hover_pill_), url.c_str());
        gtk_widget_set_visible(hover_pill_, TRUE);
    }
}

gboolean BrowserWindow::on_monitor_tick(gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (!*self->alive_token_) {
        return G_SOURCE_REMOVE;
    }
    const SystemMemoryStats stats = read_system_memory_stats();
    if (stats.available_mb > 0) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%ldM free", stats.available_mb);
        gtk_menu_button_set_label(GTK_MENU_BUTTON(self->ram_btn_), buf);
        gtk_widget_remove_css_class(self->ram_btn_, "ram-low");
        if (stats.available_mb < 100) {
            gtk_widget_add_css_class(self->ram_btn_, "ram-low");
        }
    }

    // Run auto-hibernation check every 15s (or immediately when system RAM < 115 MB)
    ++self->tick_counter_;
    if (stats.available_mb < 115 || (self->tick_counter_ % 5) == 0) {
        self->tab_manager_->run_auto_hibernate_tick(stats.available_mb);
    }
    return G_SOURCE_CONTINUE;
}

void BrowserWindow::on_window_destroy(GtkWidget*, gpointer user_data) {
    delete static_cast<BrowserWindow*>(user_data);
}

}  // namespace pibrowse
