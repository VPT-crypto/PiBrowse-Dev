#include "storage.hpp"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

namespace pibrowse {
namespace {

constexpr size_t kMaxHistoryEntries = 300;
constexpr size_t kMaxBookmarks = 200;

std::vector<std::string> split_tabs(const std::string& line) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        const size_t pos = line.find('\t', start);
        if (pos == std::string::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

bool parse_bool(const std::string& v, bool fallback) {
    if (v == "1" || v == "true") {
        return true;
    }
    if (v == "0" || v == "false") {
        return false;
    }
    return fallback;
}

}  // namespace

BrowserStorage::BrowserStorage(std::string data_dir)
    : data_dir_(std::move(data_dir)),
      settings_path_(data_dir_ + "/settings.conf"),
      bookmarks_path_(data_dir_ + "/bookmarks.tsv"),
      history_path_(data_dir_ + "/history.tsv") {
    load_bookmarks();
    load_history();
}

std::string BrowserStorage::sanitize_field(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c == '\t' || c == '\r' || c == '\n') {
            c = ' ';
        }
    }
    return out;
}

BrowserSettings BrowserStorage::load_settings() const {
    BrowserSettings s;
    std::ifstream in(settings_path_);
    if (!in.is_open()) {
        return s;
    }

    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, eq);
        const std::string val = line.substr(eq + 1);
        if (key == "search_engine") {
            const int id = std::atoi(val.c_str());
            if (id >= 0 && id <= 4) {
                s.search_engine = static_cast<SearchEngine>(id);
            }
        } else if (key == "adblock_enabled") {
            s.adblock_enabled = parse_bool(val, s.adblock_enabled);
        } else if (key == "auto_hibernate") {
            s.auto_hibernate = parse_bool(val, s.auto_hibernate);
        } else if (key == "hibernate_idle_seconds") {
            const int sec = std::atoi(val.c_str());
            if (sec >= 30 && sec <= 1800) {
                s.hibernate_idle_seconds = sec;
            }
        } else if (key == "max_live_tabs") {
            const int n = std::atoi(val.c_str());
            if (n >= 1 && n <= 8) {
                s.max_live_tabs = n;
            }
        } else if (key == "lite_youtube") {
            s.lite_youtube = parse_bool(val, s.lite_youtube);
        } else if (key == "mobile_ua") {
            s.mobile_ua = parse_bool(val, s.mobile_ua);
        } else if (key == "show_bookmarks_bar") {
            s.show_bookmarks_bar = parse_bool(val, s.show_bookmarks_bar);
        } else if (key == "default_zoom") {
            const double z = std::atof(val.c_str());
            if (z >= 0.5 && z <= 2.5) {
                s.default_zoom = z;
            }
        }
    }
    return s;
}

void BrowserStorage::save_settings(const BrowserSettings& s) const {
    std::ofstream out(settings_path_, std::ios::trunc);
    if (!out.is_open()) {
        return;
    }
    out << "search_engine=" << static_cast<int>(s.search_engine) << "\n"
        << "adblock_enabled=" << (s.adblock_enabled ? "1" : "0") << "\n"
        << "auto_hibernate=" << (s.auto_hibernate ? "1" : "0") << "\n"
        << "hibernate_idle_seconds=" << s.hibernate_idle_seconds << "\n"
        << "max_live_tabs=" << s.max_live_tabs << "\n"
        << "lite_youtube=" << (s.lite_youtube ? "1" : "0") << "\n"
        << "mobile_ua=" << (s.mobile_ua ? "1" : "0") << "\n"
        << "show_bookmarks_bar=" << (s.show_bookmarks_bar ? "1" : "0") << "\n"
        << "default_zoom=" << s.default_zoom << "\n";
}

void BrowserStorage::load_bookmarks() {
    bookmarks_.clear();
    std::ifstream in(bookmarks_path_);
    if (!in.is_open()) {
        return;
    }
    std::string line;
    while (std::getline(in, line) && bookmarks_.size() < kMaxBookmarks) {
        const auto parts = split_tabs(line);
        if (parts.size() >= 2 && !parts[1].empty()) {
            bookmarks_.push_back(BookmarkEntry{parts[0], parts[1]});
        }
    }
}

void BrowserStorage::save_bookmarks() const {
    std::ofstream out(bookmarks_path_, std::ios::trunc);
    if (!out.is_open()) {
        return;
    }
    for (const auto& b : bookmarks_) {
        out << sanitize_field(b.title) << '\t' << sanitize_field(b.url) << '\n';
    }
}

bool BrowserStorage::is_bookmarked(const std::string& url) const {
    for (const auto& b : bookmarks_) {
        if (b.url == url) {
            return true;
        }
    }
    return false;
}

bool BrowserStorage::toggle_bookmark(const std::string& title, const std::string& url) {
    if (url.empty()) {
        return false;
    }
    for (auto it = bookmarks_.begin(); it != bookmarks_.end(); ++it) {
        if (it->url == url) {
            bookmarks_.erase(it);
            save_bookmarks();
            return false;
        }
    }
    if (bookmarks_.size() >= kMaxBookmarks) {
        bookmarks_.erase(bookmarks_.begin());
    }
    const std::string label = title.empty() ? extract_host(url) : title;
    bookmarks_.push_back(BookmarkEntry{label, url});
    save_bookmarks();
    return true;
}

void BrowserStorage::remove_bookmark(const std::string& url) {
    const auto old_size = bookmarks_.size();
    bookmarks_.erase(
        std::remove_if(bookmarks_.begin(), bookmarks_.end(),
                       [&url](const BookmarkEntry& b) { return b.url == url; }),
        bookmarks_.end());
    if (bookmarks_.size() != old_size) {
        save_bookmarks();
    }
}

void BrowserStorage::load_history() {
    history_.clear();
    std::ifstream in(history_path_);
    if (!in.is_open()) {
        return;
    }
    std::string line;
    while (std::getline(in, line) && history_.size() < kMaxHistoryEntries) {
        const auto parts = split_tabs(line);
        if (parts.size() >= 3 && !parts[2].empty()) {
            const std::int64_t ts = std::strtoll(parts[0].c_str(), nullptr, 10);
            history_.push_back(HistoryEntry{ts, parts[1], parts[2]});
        }
    }
}

void BrowserStorage::save_history() const {
    std::ofstream out(history_path_, std::ios::trunc);
    if (!out.is_open()) {
        return;
    }
    for (const auto& h : history_) {
        out << h.timestamp << '\t' << sanitize_field(h.title) << '\t' << sanitize_field(h.url) << '\n';
    }
}

void BrowserStorage::record_history(const std::string& title, const std::string& url) {
    if (url.empty() || url.rfind("about:", 0) == 0) {
        return;
    }
    const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
    // Collapse consecutive duplicate visits to the same URL
    if (!history_.empty() && history_.front().url == url) {
        if (!title.empty()) {
            history_.front().title = title;
        }
        history_.front().timestamp = now;
        save_history();
        return;
    }
    const std::string label = title.empty() ? extract_host(url) : title;
    history_.insert(history_.begin(), HistoryEntry{now, label, url});
    if (history_.size() > kMaxHistoryEntries) {
        history_.resize(kMaxHistoryEntries);
    }
    save_history();
}

void BrowserStorage::clear_history() {
    history_.clear();
    save_history();
}

}  // namespace pibrowse
