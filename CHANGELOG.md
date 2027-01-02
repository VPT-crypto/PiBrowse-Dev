# Changelog

All notable changes to **PiBrowse** are documented in this file.

## [1.0.0] — 2027-01-03 (Full Lightweight Overhaul & English Docs)

### Added
- **Memory & speed engine (`src/web_view.{hpp,cpp}`):**
  - Tight `WebKitMemoryPressureSettings` on `WebKitWebContext` (`180 MB`, conservative `0.35`, strict `0.55`, `kill = 0.0`, poll `3s`) and `WebKitNetworkSession` (`48 MB`).
  - `WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER` and `enable-page-cache = FALSE` to stop >400 MB memory growth and gradual slowdown across navigations.
  - Native `WebKitUserContentFilterStore` ad/tracker shield (31 rules, compiled once and cached on disk, one-click toolbar toggle).
  - Real `WebKitDownload` support (`decide-destination`, sanitized & deduplicated filenames in `~/Downloads`, progress, cancel, clear).
  - Live `/proc/meminfo` & `/proc/self/statm` reader (zero subprocesses) powering toolbar RAM pill and memory popover.
- **Video & media support:**
  - Enabled HTML5 media, MSE (`enable-mediasource`), Media Capabilities, WebAudio, site-specific quirks, and user-gesture autoplay protection.
  - Wired `enter-fullscreen` / `leave-fullscreen` to toggle fullscreen video cleanly.
  - Added toggleable **Lite YouTube** (`youtube.com` -> `m.youtube.com`, default ON) and **Mobile User-Agent** (default OFF).
- **Real-browser features & persistence (`src/storage.{hpp,cpp}`, `src/url_utils.{hpp,cpp}`, `src/tab_manager.{hpp,cpp}`, `src/browser_window.{hpp,cpp}`):**
  - Plain-text persistence for settings, bookmarks (cap 200), and browsing history (cap 300).
  - 5 selectable search engines (`DuckDuckGo Lite (HTML)`, `DuckDuckGo`, `Google`, `Brave Search`, `Wikipedia`).
  - Auto/manual background tab hibernation (`☾`) with audio-playback protection (`♪`) and low-RAM trigger (`< 115 MB`).
  - Find-in-page bar (`Ctrl+F`), page zoom (`Ctrl+=`/`-`/`0`), toggleable bookmarks bar (`Ctrl+Shift+B`), bookmark star (`Ctrl+D`), HTTPS/HTTP security badge, hover link status pill, middle-click tab close, `Ctrl+1..9` tab switching, reopen closed tab (`Ctrl+Shift+T`), TLS error warning page, and About/History/Bookmarks dialogs.
  - `alive_token_` (`std::shared_ptr<bool>`) guard on async callbacks to prevent use-after-free when closing windows mid-operation.
- **Launcher flags (`scripts/run_pibrowse.sh`):** added `MALLOC_ARENA_MAX=2` plus optional `--no-compositing` and `--allow-dmabuf` A/B flags.

### Changed
- Converted all Markdown documentation (`README.md`, `ARCHITECTURE.md`, `BENCHMARKS.md`, `CHANGELOG.md`, `PACKAGING.md`, `ROADMAP.md`, `docs/*.md`) to **English**.
- Upgraded `CMakeLists.txt` to `1.0.0`, static core library `pibrowse_core` (`url_utils.cpp`, `storage.cpp`), and CMake `install(...)` rules.
- Removed invalid GTK4 CSS property (`text-align`) from `assets/style.css` and aligned menu labels via GTK widget alignment.
- Updated `assets/pibrowse.desktop` with `GTK_A11Y=none` and `MALLOC_ARENA_MAX=2`.

## [0.2.0] — 2027-01-01 (Stage 4 UI & Packaging)

- Built initial minimal Chrome + macOS GTK4 UI shell and `.deb` packaging guide (`PACKAGING.md`).
- Recorded real Pi Zero 2 W observation: 1 GitHub tab left `118 MiB` available; heavy video/browsing needed aggressive memory caps and media tuning.

## [0.1.0] — 2026-12-31 (Stages 1–3)

- Verified Raspberry Pi Zero 2 W (`Raspbian 13 trixie`, `armhf`, `X11 + Openbox`, `VC4 V3D 2.1`, `bwrap` sandbox).
- Installed `cmake 3.31.6`, `libgtk-4-dev 4.18.6`, `libwebkitgtk-6.0-dev 2.48.0`.
- Benchmarked `GskVulkanRenderer` (`89,524 kB` PSS) vs `GSK_RENDERER=cairo` (`57,999 kB` PSS, -35.2%).
- Benchmarked WebKitGTK 6.0 PoC (`example.com` with `DISABLE_DMABUF_RENDERER=1`: `159,242 kB` total PSS; without it: stuck at `96.6%` CPU after 8s).
