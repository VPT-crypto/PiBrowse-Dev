#include "browser_window.hpp"

#include <glib.h>

#include <memory>
#include <string>

namespace {

struct AppState {
    std::string initial_url;
    std::unique_ptr<pibrowse::SharedWebContext> shared;
};

void load_css() {
    GtkCssProvider* provider = gtk_css_provider_new();
    const char* candidates[] = {
        "assets/style.css",
        "../assets/style.css",
        "/usr/share/pibrowse/style.css",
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

    if (GdkDisplay* display = gdk_display_get_default()) {
        gtk_style_context_add_provider_for_display(
            display,
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }
    g_object_unref(provider);
}

void on_activate(GtkApplication* app, gpointer user_data) {
    auto* state = static_cast<AppState*>(user_data);
    if (!state->shared) {
        load_css();
        state->shared = std::make_unique<pibrowse::SharedWebContext>();
    }

    auto* win = new pibrowse::BrowserWindow(app, *state->shared, state->initial_url);
    win->present();
}

}  // namespace

int main(int argc, char* argv[]) {
    AppState state;
    if (argc > 1 && argv[1] && argv[1][0] != '\0') {
        state.initial_url = argv[1];
    }

    GtkApplication* app = gtk_application_new("org.pibrowse.browser", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &state);
    int status = g_application_run(G_APPLICATION(app), 1, argv);
    state.shared.reset();
    g_object_unref(app);
    return status;
}
