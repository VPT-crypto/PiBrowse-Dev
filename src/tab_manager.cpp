#include "tab_manager.hpp"

#include "url_utils.hpp"

#include <algorithm>

namespace pibrowse {

TabManager::TabManager(SharedWebContext& shared,
                       GtkWidget* tab_strip,
                       GtkWidget* content_stack,
                       TabManagerCallbacks callbacks)
    : shared_(shared),
      tab_strip_(tab_strip),
      content_stack_(content_stack),
      callbacks_(std::move(callbacks)) {}

TabManager::~TabManager() {
    alive_ = false;
    tabs_.clear();
}

std::int64_t TabManager::monotonic_sec() {
    return g_get_monotonic_time() / G_USEC_PER_SEC;
}

void TabManager::free_ctx(gpointer data, GClosure*) {
    delete static_cast<TabButtonCtx*>(data);
}

void TabManager::on_tab_select_clicked(GtkButton*, gpointer user_data) {
    auto* ctx = static_cast<TabButtonCtx*>(user_data);
    if (ctx && ctx->manager && ctx->manager->alive_) {
        ctx->manager->activate_tab(ctx->tab_id);
    }
}

void TabManager::on_tab_close_clicked(GtkButton*, gpointer user_data) {
    auto* ctx = static_cast<TabButtonCtx*>(user_data);
    if (ctx && ctx->manager && ctx->manager->alive_) {
        ctx->manager->close_tab(ctx->tab_id);
    }
}

void TabManager::on_tab_middle_click(GtkGestureClick*, gint, gdouble, gdouble, gpointer user_data) {
    auto* ctx = static_cast<TabButtonCtx*>(user_data);
    if (ctx && ctx->manager && ctx->manager->alive_) {
        auto* pending = new PendingCloseData{ctx->manager, ctx->tab_id};
        g_idle_add(handle_close_idle, pending);
    }
}

void TabManager::on_error_reload_clicked(GtkButton*, gpointer user_data) {
    auto* ctx = static_cast<TabButtonCtx*>(user_data);
    if (!ctx || !ctx->manager || !ctx->manager->alive_) {
        return;
    }
    Tab* tab = ctx->manager->find_tab(ctx->tab_id);
    if (!tab) {
        return;
    }
    const std::string target = tab->last_uri;
    if (target.empty()) {
        gtk_stack_set_visible_child_name(GTK_STACK(tab->page_stack), "blank");
        ctx->manager->notify_active_state();
        return;
    }
    tab->hibernated = false;
    ctx->manager->ensure_webview(*tab);
    gtk_stack_set_visible_child_name(GTK_STACK(tab->page_stack), "web");
    tab->web_view->load_uri(target);
    ctx->manager->update_tab_label(*tab);
    ctx->manager->notify_active_state();
}

gboolean TabManager::handle_crash_idle(gpointer user_data) {
    std::unique_ptr<PendingCrashData> data(static_cast<PendingCrashData*>(user_data));
    if (!data->manager || !data->manager->alive_) {
        return G_SOURCE_REMOVE;
    }
    Tab* tab = data->manager->find_tab(data->tab_id);
    if (tab) {
        data->manager->show_crash_page(*tab, data->reason);
    }
    return G_SOURCE_REMOVE;
}

gboolean TabManager::handle_close_idle(gpointer user_data) {
    std::unique_ptr<PendingCloseData> data(static_cast<PendingCloseData*>(user_data));
    if (!data->manager || !data->manager->alive_) {
        return G_SOURCE_REMOVE;
    }
    data->manager->close_tab(data->tab_id);
    return G_SOURCE_REMOVE;
}

Tab* TabManager::find_tab(int tab_id) {
    for (auto& tab : tabs_) {
        if (tab->id == tab_id) {
            return tab.get();
        }
    }
    return nullptr;
}

Tab* TabManager::active_tab() {
    return find_tab(active_tab_id_);
}

int TabManager::live_tab_count() const {
    int count = 0;
    for (const auto& t : tabs_) {
        if (t->web_view) {
            ++count;
        }
    }
    return count;
}

void TabManager::open_tab(const std::string& initial_url, bool activate) {
    auto tab = std::make_unique<Tab>();
    tab->id = next_tab_id_++;
    tab->last_active_sec = monotonic_sec();

    tab->tab_widget = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
    gtk_widget_add_css_class(tab->tab_widget, "tab-item");

    tab->title_label = gtk_label_new("New Tab");
    gtk_label_set_ellipsize(GTK_LABEL(tab->title_label), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(tab->title_label), 18);
    gtk_widget_set_halign(tab->title_label, GTK_ALIGN_START);

    tab->title_btn = gtk_button_new();
    gtk_widget_add_css_class(tab->title_btn, "tab-title-btn");
    gtk_widget_set_hexpand(tab->title_btn, TRUE);
    gtk_button_set_child(GTK_BUTTON(tab->title_btn), tab->title_label);
    g_signal_connect_data(tab->title_btn, "clicked",
                          G_CALLBACK(on_tab_select_clicked),
                          new TabButtonCtx{this, tab->id}, free_ctx, G_CONNECT_DEFAULT);

    // Middle-click anywhere on a tab to close it quickly
    GtkGesture* mid_click = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(mid_click), GDK_BUTTON_MIDDLE);
    g_signal_connect_data(mid_click, "pressed",
                          G_CALLBACK(on_tab_middle_click),
                          new TabButtonCtx{this, tab->id}, free_ctx, G_CONNECT_DEFAULT);
    gtk_widget_add_controller(tab->tab_widget, GTK_EVENT_CONTROLLER(mid_click));

    tab->close_btn = gtk_button_new_with_label("×");
    gtk_widget_add_css_class(tab->close_btn, "tab-close-btn");
    gtk_widget_set_valign(tab->close_btn, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(tab->close_btn, "Close tab (Ctrl+W)");
    g_signal_connect_data(tab->close_btn, "clicked",
                          G_CALLBACK(on_tab_close_clicked),
                          new TabButtonCtx{this, tab->id}, free_ctx, G_CONNECT_DEFAULT);

    gtk_box_append(GTK_BOX(tab->tab_widget), tab->title_btn);
    gtk_box_append(GTK_BOX(tab->tab_widget), tab->close_btn);
    gtk_box_append(GTK_BOX(tab_strip_), tab->tab_widget);

    // Pure white GTK box for blank new tab (zero WebProcess allocated until navigation)
    tab->page_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(tab->page_stack), GTK_STACK_TRANSITION_TYPE_NONE);
    gtk_widget_set_vexpand(tab->page_stack, TRUE);
    gtk_widget_set_hexpand(tab->page_stack, TRUE);

    tab->blank_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(tab->blank_page, "blank-page");
    gtk_stack_add_named(GTK_STACK(tab->page_stack), tab->blank_page, "blank");

    // Static GTK recovery page for crashed/OOM WebProcess (never auto-reloads)
    tab->error_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(tab->error_page, "crash-page");
    gtk_widget_set_valign(tab->error_page, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(tab->error_page, GTK_ALIGN_CENTER);

    GtkWidget* err_title = gtk_label_new("Tab stopped responding");
    gtk_widget_add_css_class(err_title, "crash-title");
    tab->error_detail_label = gtk_label_new("The rendering process stopped unexpectedly.");
    gtk_widget_add_css_class(tab->error_detail_label, "crash-detail");
    gtk_label_set_wrap(GTK_LABEL(tab->error_detail_label), TRUE);

    tab->error_reload_btn = gtk_button_new_with_label("Reload page");
    gtk_widget_add_css_class(tab->error_reload_btn, "crash-reload-btn");
    gtk_widget_set_halign(tab->error_reload_btn, GTK_ALIGN_CENTER);
    g_signal_connect_data(tab->error_reload_btn, "clicked",
                          G_CALLBACK(on_error_reload_clicked),
                          new TabButtonCtx{this, tab->id}, free_ctx, G_CONNECT_DEFAULT);

    gtk_box_append(GTK_BOX(tab->error_page), err_title);
    gtk_box_append(GTK_BOX(tab->error_page), tab->error_detail_label);
    gtk_box_append(GTK_BOX(tab->error_page), tab->error_reload_btn);
    gtk_stack_add_named(GTK_STACK(tab->page_stack), tab->error_page, "error");
    gtk_stack_set_visible_child_name(GTK_STACK(tab->page_stack), "blank");

    const std::string stack_name = "tab-" + std::to_string(tab->id);
    gtk_stack_add_named(GTK_STACK(content_stack_), tab->page_stack, stack_name.c_str());

    Tab* raw = tab.get();
    tabs_.push_back(std::move(tab));

    if (activate || active_tab_id_ == 0) {
        activate_tab(raw->id);
    }

    if (!initial_url.empty()) {
        const auto& cfg = shared_.browser_settings();
        const std::string normalized = normalize_input_to_url(
            initial_url, cfg.search_engine, cfg.lite_youtube);
        if (!normalized.empty()) {
            raw->last_uri = normalized;
            raw->title = extract_host(normalized);
            ensure_webview(*raw);
            gtk_stack_set_visible_child_name(GTK_STACK(raw->page_stack), "web");
            raw->web_view->load_uri(normalized);
            update_tab_label(*raw);
            notify_active_state();
        }
    }
}

void TabManager::close_tab(int tab_id) {
    if (tabs_.empty()) {
        return;
    }

    size_t idx = tabs_.size();
    for (size_t i = 0; i < tabs_.size(); ++i) {
        if (tabs_[i]->id == tab_id) {
            idx = i;
            break;
        }
    }
    if (idx == tabs_.size()) {
        return;
    }

    if (!tabs_[idx]->last_uri.empty()) {
        closed_urls_.push_back(tabs_[idx]->last_uri);
        if (closed_urls_.size() > 15) {
            closed_urls_.erase(closed_urls_.begin());
        }
    }

    if (tabs_.size() == 1) {
        Tab& only = *tabs_[0];
        remove_webview(only);
        only.title = "New Tab";
        only.last_uri.clear();
        only.hibernated = false;
        gtk_widget_remove_css_class(only.tab_widget, "hibernated");
        gtk_label_set_text(GTK_LABEL(only.title_label), "New Tab");
        gtk_stack_set_visible_child_name(GTK_STACK(only.page_stack), "blank");
        notify_active_state();
        return;
    }

    const bool was_active = (tabs_[idx]->id == active_tab_id_);
    remove_webview(*tabs_[idx]);

    gtk_box_remove(GTK_BOX(tab_strip_), tabs_[idx]->tab_widget);
    gtk_stack_remove(GTK_STACK(content_stack_), tabs_[idx]->page_stack);
    tabs_.erase(tabs_.begin() + static_cast<std::ptrdiff_t>(idx));

    if (was_active && !tabs_.empty()) {
        const size_t next_idx = (idx < tabs_.size()) ? idx : (tabs_.size() - 1);
        activate_tab(tabs_[next_idx]->id);
    } else {
        notify_active_state();
    }
}

void TabManager::close_active_tab() {
    if (active_tab_id_ != 0) {
        close_tab(active_tab_id_);
    }
}

void TabManager::reopen_closed_tab() {
    if (closed_urls_.empty()) {
        return;
    }
    const std::string url = closed_urls_.back();
    closed_urls_.pop_back();
    open_tab(url, true);
}

void TabManager::activate_tab(int tab_id) {
    Tab* target = find_tab(tab_id);
    if (!target) {
        return;
    }

    // Stamp departure time on previously active tab
    if (Tab* prev = active_tab(); prev && prev->id != tab_id) {
        prev->last_active_sec = monotonic_sec();
    }

    active_tab_id_ = tab_id;
    target->last_active_sec = monotonic_sec();

    for (auto& tab : tabs_) {
        if (tab->id == tab_id) {
            gtk_widget_add_css_class(tab->tab_widget, "active");
        } else {
            gtk_widget_remove_css_class(tab->tab_widget, "active");
        }
    }

    // Wake up hibernated tab on demand when selected
    if (target->hibernated && !target->last_uri.empty()) {
        target->hibernated = false;
        gtk_widget_remove_css_class(target->tab_widget, "hibernated");
        ensure_webview(*target);
        gtk_stack_set_visible_child_name(GTK_STACK(target->page_stack), "web");
        target->web_view->load_uri(target->last_uri);
        update_tab_label(*target);
    }

    const std::string stack_name = "tab-" + std::to_string(tab_id);
    gtk_stack_set_visible_child_name(GTK_STACK(content_stack_), stack_name.c_str());
    notify_active_state();
}

void TabManager::activate_tab_index(int zero_based_index) {
    if (zero_based_index < 0 || static_cast<size_t>(zero_based_index) >= tabs_.size()) {
        return;
    }
    activate_tab(tabs_[static_cast<size_t>(zero_based_index)]->id);
}

void TabManager::activate_next_tab(int step) {
    if (tabs_.size() <= 1) {
        return;
    }
    size_t idx = 0;
    for (size_t i = 0; i < tabs_.size(); ++i) {
        if (tabs_[i]->id == active_tab_id_) {
            idx = i;
            break;
        }
    }
    const int n = static_cast<int>(tabs_.size());
    const int next = (static_cast<int>(idx) + step % n + n) % n;
    activate_tab(tabs_[static_cast<size_t>(next)]->id);
}

void TabManager::ensure_webview(Tab& tab) {
    if (tab.web_view) {
        return;
    }

    const int tab_id = tab.id;
    WebViewCallbacks callbacks;
    callbacks.on_state_changed = [this, tab_id]() {
        if (!alive_) {
            return;
        }
        Tab* t = find_tab(tab_id);
        if (!t) {
            return;
        }
        update_tab_label(*t);
        if (t->id == active_tab_id_) {
            notify_active_state();
        }
    };
    callbacks.on_page_committed = [this](const std::string& title, const std::string& url) {
        if (alive_) {
            shared_.storage().record_history(title, url);
        }
    };
    callbacks.on_open_new_tab = [this](const std::string& url) {
        if (alive_) {
            open_tab(url, true);
        }
    };
    callbacks.on_process_terminated = [this, tab_id](const std::string& reason) {
        auto* pending = new PendingCrashData{this, tab_id, reason};
        g_idle_add(handle_crash_idle, pending);
    };
    callbacks.on_hover_url = [this, tab_id](const std::string& url) {
        if (alive_ && tab_id == active_tab_id_ && callbacks_.on_hover_url) {
            callbacks_.on_hover_url(url);
        }
    };
    callbacks.on_fullscreen_changed = [this, tab_id](bool entering) {
        if (alive_ && tab_id == active_tab_id_ && callbacks_.on_fullscreen_changed) {
            callbacks_.on_fullscreen_changed(entering);
        }
    };
    callbacks.on_close_requested = [this, tab_id]() {
        if (alive_) {
            auto* pending = new PendingCloseData{this, tab_id};
            g_idle_add(handle_close_idle, pending);
        }
    };

    tab.web_view = std::make_unique<WebView>(shared_, std::move(callbacks));
    gtk_stack_add_named(GTK_STACK(tab.page_stack), tab.web_view->widget(), "web");
}

void TabManager::remove_webview(Tab& tab) {
    if (!tab.web_view) {
        return;
    }
    GtkWidget* w = tab.web_view->widget();
    if (w && gtk_widget_get_parent(w) == tab.page_stack) {
        gtk_stack_remove(GTK_STACK(tab.page_stack), w);
    }
    tab.web_view.reset();
}

void TabManager::hibernate_tab(Tab& tab) {
    if (!tab.web_view || tab.id == active_tab_id_ || tab.web_view->is_playing_audio()) {
        return;
    }
    const std::string current_uri = tab.web_view->uri();
    if (!current_uri.empty()) {
        tab.last_uri = current_uri;
    }
    const std::string current_title = tab.web_view->title();
    if (!current_title.empty()) {
        tab.title = current_title;
    }
    if (tab.last_uri.empty()) {
        return;
    }
    remove_webview(tab);
    tab.hibernated = true;
    gtk_widget_add_css_class(tab.tab_widget, "hibernated");
    gtk_stack_set_visible_child_name(GTK_STACK(tab.page_stack), "blank");
    update_tab_label(tab);
}

int TabManager::hibernate_background_tabs() {
    int count = 0;
    for (auto& tab : tabs_) {
        if (tab->id != active_tab_id_ && tab->web_view && !tab->web_view->is_playing_audio()) {
            hibernate_tab(*tab);
            ++count;
        }
    }
    if (count > 0) {
        notify_active_state();
    }
    return count;
}

void TabManager::run_auto_hibernate_tick(long mem_available_mb) {
    const auto& cfg = shared_.browser_settings();
    if (!cfg.auto_hibernate) {
        return;
    }
    const std::int64_t now = monotonic_sec();

    // Collect eligible background tabs sorted oldest-first
    std::vector<Tab*> candidates;
    for (auto& tab : tabs_) {
        if (tab->id != active_tab_id_ && tab->web_view && !tab->web_view->is_playing_audio()) {
            candidates.push_back(tab.get());
        }
    }
    std::sort(candidates.begin(), candidates.end(),
              [](const Tab* a, const Tab* b) { return a->last_active_sec < b->last_active_sec; });

    bool changed = false;

    // 1. Hibernate under low system memory (< 115 MiB available on 425 MiB Pi)
    if (mem_available_mb > 0 && mem_available_mb < 115 && !candidates.empty()) {
        hibernate_tab(*candidates.front());
        candidates.erase(candidates.begin());
        changed = true;
    }

    // 2. Enforce max live tabs cap
    while (live_tab_count() > cfg.max_live_tabs && !candidates.empty()) {
        hibernate_tab(*candidates.front());
        candidates.erase(candidates.begin());
        changed = true;
    }

    // 3. Hibernate tabs idle beyond timeout
    for (Tab* tab : candidates) {
        if (now - tab->last_active_sec >= cfg.hibernate_idle_seconds) {
            hibernate_tab(*tab);
            changed = true;
        }
    }

    if (changed) {
        notify_active_state();
    }
}

void TabManager::show_crash_page(Tab& tab, const std::string& reason) {
    remove_webview(tab);
    tab.hibernated = false;
    gtk_widget_remove_css_class(tab.tab_widget, "hibernated");
    gtk_label_set_text(GTK_LABEL(tab.error_detail_label), reason.c_str());
    gtk_stack_set_visible_child_name(GTK_STACK(tab.page_stack), "error");
    tab.title = "Tab error";
    update_tab_label(tab);
    if (tab.id == active_tab_id_) {
        notify_active_state();
    }
}

void TabManager::update_tab_label(Tab& tab) {
    std::string display_title = tab.title;
    if (tab.web_view) {
        const std::string live_uri = tab.web_view->uri();
        if (!live_uri.empty()) {
            tab.last_uri = live_uri;
        }
        const std::string live_title = tab.web_view->title();
        if (!live_title.empty()) {
            tab.title = live_title;
            display_title = live_title;
        } else if (!live_uri.empty()) {
            display_title = extract_host(live_uri);
        }
        if (tab.web_view->is_playing_audio()) {
            display_title = "♪ " + display_title;
        }
    } else if (tab.hibernated) {
        display_title = "☾ " + (tab.title.empty() ? "Sleeping" : tab.title);
    }
    gtk_label_set_text(GTK_LABEL(tab.title_label),
                       display_title.empty() ? "New Tab" : display_title.c_str());
}

void TabManager::navigate_active(const std::string& raw_input) {
    Tab* tab = active_tab();
    if (!tab) {
        return;
    }

    const auto& cfg = shared_.browser_settings();
    const std::string url = normalize_input_to_url(raw_input, cfg.search_engine, cfg.lite_youtube);
    if (url.empty()) {
        remove_webview(*tab);
        tab->last_uri.clear();
        tab->title = "New Tab";
        tab->hibernated = false;
        gtk_widget_remove_css_class(tab->tab_widget, "hibernated");
        gtk_label_set_text(GTK_LABEL(tab->title_label), "New Tab");
        gtk_stack_set_visible_child_name(GTK_STACK(tab->page_stack), "blank");
        notify_active_state();
        return;
    }

    tab->hibernated = false;
    gtk_widget_remove_css_class(tab->tab_widget, "hibernated");
    tab->last_uri = url;
    tab->title = extract_host(url);
    ensure_webview(*tab);
    gtk_stack_set_visible_child_name(GTK_STACK(tab->page_stack), "web");
    tab->web_view->load_uri(url);
    update_tab_label(*tab);
    notify_active_state();
}

void TabManager::go_back() {
    if (Tab* tab = active_tab(); tab && tab->web_view) {
        tab->web_view->go_back();
    }
}

void TabManager::go_forward() {
    if (Tab* tab = active_tab(); tab && tab->web_view) {
        tab->web_view->go_forward();
    }
}

void TabManager::reload_or_stop() {
    Tab* tab = active_tab();
    if (!tab) {
        return;
    }
    if (tab->web_view) {
        if (tab->web_view->is_loading()) {
            tab->web_view->stop_loading();
        } else {
            tab->web_view->reload();
        }
    } else if (!tab->last_uri.empty()) {
        tab->hibernated = false;
        gtk_widget_remove_css_class(tab->tab_widget, "hibernated");
        ensure_webview(*tab);
        gtk_stack_set_visible_child_name(GTK_STACK(tab->page_stack), "web");
        tab->web_view->load_uri(tab->last_uri);
        notify_active_state();
    }
}

void TabManager::stop_loading() {
    if (Tab* tab = active_tab(); tab && tab->web_view && tab->web_view->is_loading()) {
        tab->web_view->stop_loading();
    }
}

void TabManager::adjust_zoom(double delta) {
    Tab* tab = active_tab();
    if (!tab || !tab->web_view) {
        return;
    }
    tab->web_view->set_zoom_level(tab->web_view->zoom_level() + delta);
    notify_active_state();
}

void TabManager::reset_zoom() {
    Tab* tab = active_tab();
    if (!tab || !tab->web_view) {
        return;
    }
    tab->web_view->set_zoom_level(1.0);
    notify_active_state();
}

void TabManager::find_text(const std::string& query, bool backwards, bool case_sensitive) {
    if (Tab* tab = active_tab(); tab && tab->web_view) {
        tab->web_view->find_text(query, backwards, case_sensitive);
    }
}

void TabManager::find_next() {
    if (Tab* tab = active_tab(); tab && tab->web_view) {
        tab->web_view->find_next();
    }
}

void TabManager::find_previous() {
    if (Tab* tab = active_tab(); tab && tab->web_view) {
        tab->web_view->find_previous();
    }
}

void TabManager::find_finish() {
    if (Tab* tab = active_tab(); tab && tab->web_view) {
        tab->web_view->find_finish();
    }
}

void TabManager::notify_active_state() {
    if (!callbacks_.on_active_changed) {
        return;
    }
    ActiveTabState state;
    state.live_tab_count = live_tab_count();
    state.total_tab_count = total_tab_count();

    if (Tab* tab = active_tab()) {
        state.title = tab->title;
        state.uri = tab->last_uri;
        state.is_hibernated = tab->hibernated;
        if (tab->web_view) {
            state.has_webview = true;
            const std::string live_uri = tab->web_view->uri();
            if (!live_uri.empty()) {
                state.uri = live_uri;
            }
            state.can_go_back = tab->web_view->can_go_back();
            state.can_go_forward = tab->web_view->can_go_forward();
            state.is_loading = tab->web_view->is_loading();
            state.is_playing_audio = tab->web_view->is_playing_audio();
            state.progress = tab->web_view->progress();
            state.zoom_level = tab->web_view->zoom_level();
        } else {
            state.has_webview = !tab->last_uri.empty();
        }
    }
    callbacks_.on_active_changed(state);
}

}  // namespace pibrowse
