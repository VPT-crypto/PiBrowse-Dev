#pragma once

#include <string>

namespace pibrowse {

enum class SearchEngine {
    DuckDuckGoHtml = 0,
    DuckDuckGo = 1,
    Google = 2,
    Brave = 3,
    Wikipedia = 4,
};

// Return display name for a search engine ID
const char* search_engine_name(SearchEngine engine);

// Return search URL prefix for a search engine ID
const char* search_engine_prefix(SearchEngine engine);

// Normalize address-bar input into a navigable URL:
// - Empty/whitespace -> returns "" (keeps blank white new tab)
// - Known scheme (http://, https://, file://, about:) -> kept as-is
// - Domain, localhost, or IPv4 -> adds http:// (local/IP) or https://
// - Otherwise -> encodes into selected search engine URL
// When lite_youtube is true, desktop youtube.com URLs map to m.youtube.com
std::string normalize_input_to_url(
    const std::string& raw_input,
    SearchEngine engine = SearchEngine::DuckDuckGoHtml,
    bool lite_youtube = true);

// Rewrite www.youtube.com / youtube.com URLs to m.youtube.com preserving path and query
std::string rewrite_lite_youtube_url(const std::string& url);

// Percent-encode a query string (UTF-8 byte-safe)
std::string url_encode(const std::string& value);

// Check whether a URL uses HTTPS
bool is_https_url(const std::string& url);

// Extract a short host label for UI display (fallback to full string)
std::string extract_host(const std::string& url);

// Sanitize a download filename so it cannot escape the download directory
std::string sanitize_filename(const std::string& name);

}  // namespace pibrowse
