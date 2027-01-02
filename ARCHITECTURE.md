# PiBrowse Architecture (1.0.0)

This document describes the architecture of **PiBrowse 1.0.0** built with **pure GTK4 + WebKitGTK 6.0** on **Raspberry Pi Zero 2 W (`armhf`, X11 + Openbox)**.

## 1. Design Principles

1. **Stay under 425 MiB usable RAM:** every architectural choice targets preventing WebKit memory ballooning and ZRAM thrashing.
2. **Pure GTK4, zero bloat:** no `libadwaita`, no SQLite, no JSON libraries, no background daemons, no animations or shadows.
3. **JavaScript stays ON; video works:** reduce RAM via memory pressure tuning, cache model, disabled page cache, tab hibernation, and native ad/tracker blocking — never by disabling JS or HTML5 video.
4. **No hardcoded `setenv()` in C++:** renderer and glibc environment flags live in `scripts/run_pibrowse.sh` and `assets/pibrowse.desktop`.

## 2. Module Breakdown

| File / Module | Responsibility | Dependencies |
| --- | --- | --- |
| `src/main.cpp` | Initializes `GtkApplication`, loads `assets/style.css` (local, `/usr/share/pibrowse/style.css`, or `PIBROWSER_STYLE_PATH`), owns shared `SharedWebContext`, launches `BrowserWindow`. | GTK4, WebKitGTK 6.0 |
| `src/url_utils.{hpp,cpp}` | Address-bar normalization (scheme, domain, `localhost`, IPv4, 5 search engines), UTF-8 percent-encoding, Lite YouTube rewrite (`m.youtube.com`), HTTPS check, host extraction, download filename sanitization. | Pure C++17 (`pibrowse_core`) |
| `src/storage.{hpp,cpp}` | Plain-text persistence in `$XDG_DATA_HOME/pibrowse`: `settings.conf`, `bookmarks.tsv` (cap 200), `history.tsv` (cap 300). | Pure C++17 (`pibrowse_core`) |
| `src/web_view.{hpp,cpp}` | `SharedWebContext` (memory pressure limits, `DOCUMENT_VIEWER` cache model, `WebKitSettings` for media/video, `WebKitUserContentFilterStore` ad/tracker shield, `WebKitDownload` handler, `/proc` RAM reader) and RAII `WebView` wrapper with full signal disconnection. | GTK4, WebKitGTK 6.0 |
| `src/tab_manager.{hpp,cpp}` | Dynamic multi-tab lifecycle, lazy-init blank white tabs, automatic/manual background tab hibernation with audio protection, reopen closed tabs, middle-click close, zoom/find routing, crash recovery via `g_idle_add`. | GTK4, `web_view`, `url_utils` |
| `src/browser_window.{hpp,cpp}` | Frameless GTK4 window (Chrome + macOS dark tab bar, 3 window buttons, rounded address pill, shield button, live RAM popover, downloads popover, menu popover, optional bookmarks bar, find bar, hover link pill, fullscreen video toggle, shortcuts, `alive_token_` async safety). | GTK4, `tab_manager` |
| `assets/style.css` | Minimal GTK4 CSS (no outer window rounding/shadows on X11/Openbox, no invalid CSS properties, zero animations). | GTK CSS |
| `assets/pibrowse.desktop` | Desktop menu entry with `GSK_RENDERER=cairo`, `WEBKIT_DISABLE_DMABUF_RENDERER=1`, `GTK_A11Y=none`, `MALLOC_ARENA_MAX=2`. | FreeDesktop |

## 3. Memory Control Strategy (Fixing >400 MB Ballooning)

1. **`WebKitMemoryPressureSettings` (construct-only on `WebKitWebContext`):**
   - Web process: `memory_limit = 180 MB`, `conservative = 0.35`, `strict = 0.55`, `kill = 0.0`, `poll_interval = 3.0s`.
   - Network process: `memory_limit = 48 MB`, `conservative = 0.40`, `strict = 0.65`, `kill = 0.0`, `poll_interval = 5.0s`.
   - `kill_threshold = 0.0` avoids abruptly killing active video streams while letting strict GC reclaim caches aggressively.
2. **Cache model & page cache:**
   - `WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER` minimizes in-memory resource caches while disk HTTP cache (`$XDG_CACHE_HOME/pibrowse`) speeds up repeat visits.
   - `enable-page-cache = FALSE` prevents old DOM trees and decoded bitmaps from accumulating across navigations (the primary cause of progressive slowdown).
3. **Background tab hibernation (`TabManager`):**
   - Polls every 15s (or every 3s when `MemAvailable < 115 MB`).
   - Sleeps inactive background tabs exceeding `max_live_tabs` (`2`) or idle time (`120s`), and immediately sleeps the oldest background tab under low system RAM.
   - Never sleeps the active tab or any tab with `webkit_web_view_is_playing_audio() == TRUE`.
   - Drops the `WebView` completely and restores it on click.
4. **Native content blocker (`WebKitUserContentFilterStore`):**
   - Compiles a compact 31-rule ad/tracker JSON list once to disk cache and loads it asynchronously on startup, reducing third-party script/RAM overhead without disabling JavaScript.
5. **Allocator fragmentation cap:**
   - `MALLOC_ARENA_MAX=2` in `scripts/run_pibrowse.sh` and `assets/pibrowse.desktop`.
6. **Clean teardown:**
   - Every `WebView` tracks and disconnects all 13 `gulong` signal IDs before unreffing.
   - `web-process-terminated` defers `WebView` destruction via `g_idle_add` and renders a static GTK recovery page with a manual Reload button.
   - Closing tabs never calls `webkit_web_view_terminate_web_process()` to avoid terminating shared processes.

## 4. Video & Media Configuration

- `enable-media = TRUE`, `enable-mediasource = TRUE`, `enable-media-capabilities = TRUE`, `enable-webaudio = TRUE`, `enable-site-specific-quirks = TRUE`.
- `media-playback-requires-user-gesture = TRUE` prevents background autoplay storms.
- `enable-webgl = FALSE`, `enable-webrtc = FALSE`, `enable-media-stream = FALSE`, `enable-smooth-scrolling = FALSE`.
- `hardware-acceleration-policy = WEBKIT_HARDWARE_ACCELERATION_POLICY_ON_DEMAND`.
- `enter-fullscreen` / `leave-fullscreen` toggle window fullscreen and hide/restore browser chrome.
- Optional *Lite YouTube* (`m.youtube.com`, ON by default) and *Mobile User-Agent* (OFF by default) reduce heavy desktop SPA JS payloads.

## 5. Build & Packaging

- Standard C++17 via CMake + `pkg-config` (`IMPORTED_TARGET` for `gtk4` and `webkitgtk-6.0`).
- Always build single-threaded on Pi Zero 2 W:
  ```bash
  cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
  cmake --build build -j1
  ```
- Keep system default `time64` (`t64`) flags untouched; do not enable LTO.

## 6. Architecture Diagram

```mermaid
flowchart TD
    App["GtkApplication (main.cpp)"] --> Shared["SharedWebContext (MemoryPressure + FilterStore + Downloads + Settings)"]
    App --> Win["BrowserWindow (GTK4 chrome, popovers, shortcuts, /proc RAM pill)"]
    Win --> TabMgr["TabManager (multi-tab + lazy-init + auto-hibernation)"]
    TabMgr --> Blank["New Tab: pure white GtkBox"]
    TabMgr --> View["WebView wrapper (WebKitWebView + video/find/TLS/signals)"]
    TabMgr --> Crash["Static GTK crash page (g_idle_add cleanup)"]
    Shared --> Store["BrowserStorage (plain-text settings/bookmarks/history)"]
    TabMgr --> Url["url_utils (URL/search/Lite YouTube/sanitize)"]
```
