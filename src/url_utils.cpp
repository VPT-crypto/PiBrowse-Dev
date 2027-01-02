#include "url_utils.hpp"

#include <cctype>
#include <cstdio>

namespace pibrowse {
namespace {

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

bool starts_with_ci(const std::string& s, const std::string& prefix) {
    if (s.size() < prefix.size()) {
        return false;
    }
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(s[i])) !=
            std::tolower(static_cast<unsigned char>(prefix[i]))) {
            return false;
        }
    }
    return true;
}

bool has_whitespace(const std::string& s) {
    for (unsigned char c : s) {
        if (std::isspace(c)) {
            return true;
        }
    }
    return false;
}

bool is_localhost_or_ip(const std::string& host_port) {
    const std::string authority = host_port.substr(0, host_port.find('/'));
    const std::string host = authority.substr(0, authority.find(':'));
    if (host.empty()) {
        return false;
    }
    if (starts_with_ci(host, "localhost") && host.size() == 9) {
        return true;
    }

    int dots = 0;
    int part = -1;
    for (char c : host) {
        if (c == '.') {
            if (part < 0 || part > 255) {
                return false;
            }
            ++dots;
            part = -1;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            part = (part < 0 ? 0 : part * 10) + (c - '0');
            if (part > 255) {
                return false;
            }
        } else {
            return false;
        }
    }
    return dots == 3 && part >= 0 && part <= 255;
}

bool looks_like_domain(const std::string& s) {
    if (has_whitespace(s)) {
        return false;
    }
    if (is_localhost_or_ip(s)) {
        return true;
    }
    const std::string authority = s.substr(0, s.find('/'));
    const std::string host = authority.substr(0, authority.find(':'));
    const size_t dot = host.find('.');
    if (dot == std::string::npos || dot == 0 || dot == host.size() - 1) {
        return false;
    }
    const size_t last_dot = host.rfind('.');
    if (last_dot + 2 >= host.size()) {
        return false;
    }
    for (size_t i = last_dot + 1; i < host.size(); ++i) {
        if (!std::isalpha(static_cast<unsigned char>(host[i]))) {
            return false;
        }
    }
    return true;
}

}  // namespace

const char* search_engine_name(SearchEngine engine) {
    switch (engine) {
        case SearchEngine::DuckDuckGoHtml: return "DuckDuckGo Lite (HTML)";
        case SearchEngine::DuckDuckGo: return "DuckDuckGo";
        case SearchEngine::Google: return "Google";
        case SearchEngine::Brave: return "Brave Search";
        case SearchEngine::Wikipedia: return "Wikipedia";
    }
    return "DuckDuckGo Lite (HTML)";
}

const char* search_engine_prefix(SearchEngine engine) {
    switch (engine) {
        case SearchEngine::DuckDuckGoHtml: return "https://html.duckduckgo.com/html/?q=";
        case SearchEngine::DuckDuckGo: return "https://duckduckgo.com/?q=";
        case SearchEngine::Google: return "https://www.google.com/search?q=";
        case SearchEngine::Brave: return "https://search.brave.com/search?q=";
        case SearchEngine::Wikipedia: return "https://en.wikipedia.org/w/index.php?search=";
    }
    return "https://html.duckduckgo.com/html/?q=";
}

std::string url_encode(const std::string& value) {
    std::string encoded;
    encoded.reserve(value.size() * 2);
    for (unsigned char c : value) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded.push_back(static_cast<char>(c));
        } else if (c == ' ') {
            encoded.push_back('+');
        } else {
            char buf[4];
            std::snprintf(buf, sizeof(buf), "%%%02X", c);
            encoded.append(buf);
        }
    }
    return encoded;
}

std::string rewrite_lite_youtube_url(const std::string& url) {
    constexpr const char* kHttpsWww = "https://www.youtube.com";
    constexpr const char* kHttpsBare = "https://youtube.com";
    constexpr const char* kHttpWww = "http://www.youtube.com";
    constexpr const char* kHttpBare = "http://youtube.com";

    auto matches_boundary = [](const std::string& s, size_t len) {
        return s.size() == len || s[len] == '/' || s[len] == '?' || s[len] == '#';
    };

    if (starts_with_ci(url, kHttpsWww) && matches_boundary(url, 23)) {
        return "https://m.youtube.com" + url.substr(23);
    }
    if (starts_with_ci(url, kHttpsBare) && matches_boundary(url, 19)) {
        return "https://m.youtube.com" + url.substr(19);
    }
    if (starts_with_ci(url, kHttpWww) && matches_boundary(url, 22)) {
        return "https://m.youtube.com" + url.substr(22);
    }
    if (starts_with_ci(url, kHttpBare) && matches_boundary(url, 18)) {
        return "https://m.youtube.com" + url.substr(18);
    }
    return url;
}

std::string normalize_input_to_url(const std::string& raw_input,
                                   SearchEngine engine,
                                   bool lite_youtube) {
    std::string input = trim(raw_input);
    if (input.empty()) {
        return "";
    }

    std::string result;
    if (starts_with_ci(input, "http://") ||
        starts_with_ci(input, "https://") ||
        starts_with_ci(input, "file://") ||
        starts_with_ci(input, "about:")) {
        result = input;
    } else if (looks_like_domain(input)) {
        result = is_localhost_or_ip(input) ? ("http://" + input) : ("https://" + input);
    } else {
        result = std::string(search_engine_prefix(engine)) + url_encode(input);
    }

    if (lite_youtube) {
        result = rewrite_lite_youtube_url(result);
    }
    return result;
}

bool is_https_url(const std::string& url) {
    return starts_with_ci(url, "https://");
}

std::string extract_host(const std::string& url) {
    size_t start = 0;
    const size_t scheme = url.find("://");
    if (scheme != std::string::npos) {
        start = scheme + 3;
    }
    size_t end = url.find('/', start);
    if (end == std::string::npos) {
        end = url.find('?', start);
    }
    if (end == std::string::npos) {
        return url.substr(start);
    }
    return url.substr(start, end - start);
}

std::string sanitize_filename(const std::string& name) {
    std::string base = name;
    const size_t slash = base.find_last_of("/\\");
    if (slash != std::string::npos) {
        base = base.substr(slash + 1);
    }
    if (base.empty() || base == "." || base == "..") {
        return "download.bin";
    }
    for (char& c : base) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (uc < 32 || c == '/' || c == '\\' || c == ':' || c == '*' ||
            c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
            c = '_';
        }
    }
    return base;
}

}  // namespace pibrowse
