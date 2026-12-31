#pragma once

#include <gtk/gtk.h>
#include <webkit/webkit.h>
#include <string>

// Cửa sổ chính của trình duyệt PiBrowse (Giai đoạn 4: khung giao diện GTK4 + WebKitGTK)
class BrowserWindow {
public:
    BrowserWindow(GtkApplication* app, const std::string& initial_url);
    ~BrowserWindow() = default;

    void present();

private:
    void build_ui();
    void ensure_webview();
    void navigate_to(const std::string& input);

    static void on_close_clicked(GtkButton* btn, gpointer user_data);
    static void on_minimize_clicked(GtkButton* btn, gpointer user_data);
    static void on_maximize_clicked(GtkButton* btn, gpointer user_data);
    static void on_back_clicked(GtkButton* btn, gpointer user_data);
    static void on_forward_clicked(GtkButton* btn, gpointer user_data);
    static void on_reload_clicked(GtkButton* btn, gpointer user_data);
    static void on_address_activate(GtkEntry* entry, gpointer user_data);
    static void on_new_tab_clicked(GtkButton* btn, gpointer user_data);
    static void on_load_changed(WebKitWebView* view, WebKitLoadEvent event, gpointer user_data);
    static void on_progress_changed(GObject* obj, GParamSpec* pspec, gpointer user_data);

    GtkWidget* window_ = nullptr;
    GtkWidget* tab_title_label_ = nullptr;
    GtkWidget* back_btn_ = nullptr;
    GtkWidget* forward_btn_ = nullptr;
    GtkWidget* reload_btn_ = nullptr;
    GtkWidget* address_entry_ = nullptr;
    GtkWidget* progress_bar_ = nullptr;
    GtkWidget* content_stack_ = nullptr;
    GtkWidget* blank_page_ = nullptr;
    GtkWidget* web_view_ = nullptr;
};
