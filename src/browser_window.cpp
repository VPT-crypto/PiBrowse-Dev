#include "browser_window.hpp"

BrowserWindow::BrowserWindow(GtkApplication* app, const std::string& initial_url) {
    window_ = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window_), "PiBrowse");
    gtk_window_set_default_size(GTK_WINDOW(window_), 960, 600);
    // Ẩn thanh tiêu đề mặc định của Openbox để dùng thanh tab tối + 3 nút macOS
    gtk_window_set_decorated(GTK_WINDOW(window_), FALSE);
    gtk_widget_add_css_class(window_, "pibrowse-window");

    build_ui();

    if (!initial_url.empty()) {
        navigate_to(initial_url);
    }
}

void BrowserWindow::present() {
    gtk_window_present(GTK_WINDOW(window_));
}

void BrowserWindow::build_ui() {
    GtkWidget* root_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_child(GTK_WINDOW(window_), root_box);

    // Cho phép kéo cửa sổ bằng thanh tab trên X11/Openbox
    GtkWidget* drag_handle = gtk_window_handle_new();
    gtk_box_append(GTK_BOX(root_box), drag_handle);

    GtkWidget* tab_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_add_css_class(tab_bar, "tab-bar");
    gtk_window_handle_set_child(GTK_WINDOW_HANDLE(drag_handle), tab_bar);

    // Ba nút cửa sổ đỏ, vàng, xanh
    GtkWidget* win_controls = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 7);
    gtk_widget_add_css_class(win_controls, "win-controls");
    gtk_widget_set_valign(win_controls, GTK_ALIGN_CENTER);

    GtkWidget* close_btn = gtk_button_new();
    gtk_widget_add_css_class(close_btn, "win-btn");
    gtk_widget_add_css_class(close_btn, "win-close");
    gtk_widget_set_tooltip_text(close_btn, "Đóng");
    g_signal_connect(close_btn, "clicked", G_CALLBACK(on_close_clicked), this);

    GtkWidget* min_btn = gtk_button_new();
    gtk_widget_add_css_class(min_btn, "win-btn");
    gtk_widget_add_css_class(min_btn, "win-minimize");
    gtk_widget_set_tooltip_text(min_btn, "Thu nhỏ");
    g_signal_connect(min_btn, "clicked", G_CALLBACK(on_minimize_clicked), this);

    GtkWidget* max_btn = gtk_button_new();
    gtk_widget_add_css_class(max_btn, "win-btn");
    gtk_widget_add_css_class(max_btn, "win-maximize");
    gtk_widget_set_tooltip_text(max_btn, "Phóng to / Khôi phục");
    g_signal_connect(max_btn, "clicked", G_CALLBACK(on_maximize_clicked), this);

    gtk_box_append(GTK_BOX(win_controls), close_btn);
    gtk_box_append(GTK_BOX(win_controls), min_btn);
    gtk_box_append(GTK_BOX(win_controls), max_btn);
    gtk_box_append(GTK_BOX(tab_bar), win_controls);

    // Tab mẫu đầu tiên (GĐ5 sẽ mở rộng quản lý nhiều tab động)
    GtkWidget* tab_item = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_add_css_class(tab_item, "tab-item");
    gtk_widget_add_css_class(tab_item, "active");

    tab_title_label_ = gtk_label_new("Tab mới");
    gtk_label_set_ellipsize(GTK_LABEL(tab_title_label_), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(tab_title_label_), 22);
    gtk_widget_add_css_class(tab_title_label_, "tab-title-btn");

    GtkWidget* tab_close_btn = gtk_button_new_with_label("×");
    gtk_widget_add_css_class(tab_close_btn, "tab-close-btn");
    gtk_widget_set_valign(tab_close_btn, GTK_ALIGN_CENTER);

    gtk_box_append(GTK_BOX(tab_item), tab_title_label_);
    gtk_box_append(GTK_BOX(tab_item), tab_close_btn);
    gtk_box_append(GTK_BOX(tab_bar), tab_item);

    // Nút dấu cộng mở tab mới
    GtkWidget* new_tab_btn = gtk_button_new_with_label("+");
    gtk_widget_add_css_class(new_tab_btn, "new-tab-btn");
    gtk_widget_set_tooltip_text(new_tab_btn, "Tab mới");
    g_signal_connect(new_tab_btn, "clicked", G_CALLBACK(on_new_tab_clicked), this);
    gtk_box_append(GTK_BOX(tab_bar), new_tab_btn);

    // Thanh điều hướng: Back, Forward, Reload và thanh địa chỉ bo tròn
    GtkWidget* nav_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_add_css_class(nav_bar, "nav-bar");
    gtk_box_append(GTK_BOX(root_box), nav_bar);

    back_btn_ = gtk_button_new_with_label("←");
    gtk_widget_add_css_class(back_btn_, "nav-btn");
    gtk_widget_set_sensitive(back_btn_, FALSE);
    g_signal_connect(back_btn_, "clicked", G_CALLBACK(on_back_clicked), this);

    forward_btn_ = gtk_button_new_with_label("→");
    gtk_widget_add_css_class(forward_btn_, "nav-btn");
    gtk_widget_set_sensitive(forward_btn_, FALSE);
    g_signal_connect(forward_btn_, "clicked", G_CALLBACK(on_forward_clicked), this);

    reload_btn_ = gtk_button_new_with_label("↻");
    gtk_widget_add_css_class(reload_btn_, "nav-btn");
    gtk_widget_set_sensitive(reload_btn_, FALSE);
    g_signal_connect(reload_btn_, "clicked", G_CALLBACK(on_reload_clicked), this);

    address_entry_ = gtk_entry_new();
    gtk_widget_add_css_class(address_entry_, "address-bar");
    gtk_widget_set_hexpand(address_entry_, TRUE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(address_entry_), "Nhập URL hoặc tìm kiếm...");
    g_signal_connect(address_entry_, "activate", G_CALLBACK(on_address_activate), this);

    gtk_box_append(GTK_BOX(nav_bar), back_btn_);
    gtk_box_append(GTK_BOX(nav_bar), forward_btn_);
    gtk_box_append(GTK_BOX(nav_bar), reload_btn_);
    gtk_box_append(GTK_BOX(nav_bar), address_entry_);

    // Thanh tiến trình tải trang mảnh 2px
    progress_bar_ = gtk_progress_bar_new();
    gtk_widget_add_css_class(progress_bar_, "load-progress");
    gtk_widget_set_visible(progress_bar_, FALSE);
    gtk_box_append(GTK_BOX(root_box), progress_bar_);

    // Khu vực nội dung (mặc định trang trắng hoàn toàn)
    content_stack_ = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(content_stack_), GTK_STACK_TRANSITION_TYPE_NONE);
    gtk_widget_add_css_class(content_stack_, "content-area");
    gtk_widget_set_vexpand(content_stack_, TRUE);
    gtk_widget_set_hexpand(content_stack_, TRUE);
    gtk_box_append(GTK_BOX(root_box), content_stack_);

    blank_page_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(blank_page_, "blank-page");
    gtk_stack_add_named(GTK_STACK(content_stack_), blank_page_, "blank");
    gtk_stack_set_visible_child_name(GTK_STACK(content_stack_), "blank");
}

void BrowserWindow::ensure_webview() {
    if (web_view_ != nullptr) {
        return;
    }

    web_view_ = webkit_web_view_new();
    gtk_widget_set_vexpand(web_view_, TRUE);
    gtk_widget_set_hexpand(web_view_, TRUE);

    g_signal_connect(web_view_, "load-changed", G_CALLBACK(on_load_changed), this);
    g_signal_connect(web_view_, "notify::estimated-load-progress", G_CALLBACK(on_progress_changed), this);

    gtk_stack_add_named(GTK_STACK(content_stack_), web_view_, "web");
}

void BrowserWindow::navigate_to(const std::string& input) {
    if (input.empty()) {
        return;
    }

    ensure_webview();
    std::string target = input;
    if (target.find("://") == std::string::npos) {
        target = "https://" + target;
    }

    gtk_stack_set_visible_child_name(GTK_STACK(content_stack_), "web");
    gtk_widget_set_sensitive(reload_btn_, TRUE);
    webkit_web_view_load_uri(WEBKIT_WEB_VIEW(web_view_), target.c_str());
}

void BrowserWindow::on_close_clicked(GtkButton*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    gtk_window_close(GTK_WINDOW(self->window_));
}

void BrowserWindow::on_minimize_clicked(GtkButton*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    gtk_window_minimize(GTK_WINDOW(self->window_));
}

void BrowserWindow::on_maximize_clicked(GtkButton*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (gtk_window_is_maximized(GTK_WINDOW(self->window_))) {
        gtk_window_unmaximize(GTK_WINDOW(self->window_));
    } else {
        gtk_window_maximize(GTK_WINDOW(self->window_));
    }
}

void BrowserWindow::on_back_clicked(GtkButton*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (self->web_view_) {
        webkit_web_view_go_back(WEBKIT_WEB_VIEW(self->web_view_));
    }
}

void BrowserWindow::on_forward_clicked(GtkButton*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (self->web_view_) {
        webkit_web_view_go_forward(WEBKIT_WEB_VIEW(self->web_view_));
    }
}

void BrowserWindow::on_reload_clicked(GtkButton*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (self->web_view_) {
        webkit_web_view_reload(WEBKIT_WEB_VIEW(self->web_view_));
    }
}

void BrowserWindow::on_address_activate(GtkEntry* entry, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    const char* text = gtk_editable_get_text(GTK_EDITABLE(entry));
    if (text && *text) {
        self->navigate_to(text);
    }
}

void BrowserWindow::on_new_tab_clicked(GtkButton*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    // GĐ4: chuyển về trang trắng; GĐ5 sẽ tạo tab mới độc lập
    gtk_stack_set_visible_child_name(GTK_STACK(self->content_stack_), "blank");
    gtk_editable_set_text(GTK_EDITABLE(self->address_entry_), "");
    gtk_label_set_text(GTK_LABEL(self->tab_title_label_), "Tab mới");
}

void BrowserWindow::on_load_changed(WebKitWebView* view, WebKitLoadEvent event, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    const char* uri = webkit_web_view_get_uri(view);
    if (uri && *uri) {
        gtk_editable_set_text(GTK_EDITABLE(self->address_entry_), uri);
    }

    gtk_widget_set_sensitive(self->back_btn_, webkit_web_view_can_go_back(view));
    gtk_widget_set_sensitive(self->forward_btn_, webkit_web_view_can_go_forward(view));

    if (event == WEBKIT_LOAD_FINISHED) {
        const char* title = webkit_web_view_get_title(view);
        gtk_label_set_text(GTK_LABEL(self->tab_title_label_), (title && *title) ? title : "PiBrowse");
        gtk_widget_set_visible(self->progress_bar_, FALSE);
    }
}

void BrowserWindow::on_progress_changed(GObject* obj, GParamSpec*, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    double progress = webkit_web_view_get_estimated_load_progress(WEBKIT_WEB_VIEW(obj));
    if (progress > 0.0 && progress < 1.0) {
        gtk_widget_set_visible(self->progress_bar_, TRUE);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(self->progress_bar_), progress);
    } else {
        gtk_widget_set_visible(self->progress_bar_, FALSE);
    }
}
