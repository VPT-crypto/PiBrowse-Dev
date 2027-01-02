#pragma once

#include "url_utils.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace pibrowse {

struct BookmarkEntry {
    std::string title;
    std::string url;
};

struct HistoryEntry {
    std::int64_t timestamp = 0;
    std::string title;
    std::string url;
};

struct BrowserSettings {
    SearchEngine search_engine = SearchEngine::DuckDuckGoHtml;
    bool adblock_enabled = true;
    bool auto_hibernate = true;
    int hibernate_idle_seconds = 120;
    int max_live_tabs = 2;
    bool lite_youtube = true;
    bool mobile_ua = false;
    bool show_bookmarks_bar = false;
    double default_zoom = 1.0;
};

// Lightweight plain-text persistence under ~/.local/share/pibrowse (zero SQLite/JSON overhead)
class BrowserStorage {
public:
    explicit BrowserStorage(std::string data_dir);

    const std::string& data_dir() const { return data_dir_; }

    BrowserSettings load_settings() const;
    void save_settings(const BrowserSettings& settings) const;

    const std::vector<BookmarkEntry>& bookmarks() const { return bookmarks_; }
    bool is_bookmarked(const std::string& url) const;
    bool toggle_bookmark(const std::string& title, const std::string& url);
    void remove_bookmark(const std::string& url);

    const std::vector<HistoryEntry>& history() const { return history_; }
    void record_history(const std::string& title, const std::string& url);
    void clear_history();

private:
    void load_bookmarks();
    void save_bookmarks() const;
    void load_history();
    void save_history() const;

    static std::string sanitize_field(const std::string& s);

    std::string data_dir_;
    std::string settings_path_;
    std::string bookmarks_path_;
    std::string history_path_;

    std::vector<BookmarkEntry> bookmarks_;
    std::vector<HistoryEntry> history_;
};

}  // namespace pibrowse
