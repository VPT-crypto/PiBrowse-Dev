#include "browser_window.hpp"
#include <glib.h>
#include <string>

struct AppConfig {
    std::string initial_url;
};

static void load_css() {
    GtkCssProvider* provider = gtk_css_provider_new();
    const char* candidates[] = {
        "assets/style.css",
        "../assets/style.css",
#ifdef PIBROWSE_STYLE_PATH
        PIBROWSER_STYLE_PATH,
#endif
    };

    for (const char* path : candidates) {
        if (g_file_test(path, G_FILE_TEST_EXISTS)) {
            gtk_css_provider_load_from_path(provider, path);
            break;
        }
    }

    GdkDisplay* display = gdk_display_get_default();
    if (display) {
        gtk_style_context_add_provider_for_display(
            display,
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    }
    g_object_unref(provider);
}

static void on_activate(GtkApplication* app, gpointer user_data) {
    auto* cfg = static_cast<AppConfig*>(user_data);
    load_css();
    // Giao diện gắn với vòng đời GtkApplication
    auto* win = new BrowserWindow(app, cfg->initial_url);
    win->present();
}

int main(int argc, char* argv[]) {
    AppConfig cfg;
    if (argc > 1 && argv[1] && argv[1][0] != '\0') {
        cfg.initial_url = argv[1];
    }

    GtkApplication* app = gtk_application_new("org.pibrowse.browser", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &cfg);
    int status = g_application_run(G_APPLICATION(app), 1, argv);
    g_object_unref(app);
    return status;
}
