# PiBrowse

**PiBrowse** is a lightweight, full-featured, general-purpose web browser written in **C++17**, **pure GTK4**, **WebKitGTK 6.0**, **CMake**, and **GTK CSS**, engineered specifically for the **Raspberry Pi Zero 2 W (512 MB RAM, `armhf`)**.

> **Current status:** **PiBrowse 1.0.0** source overhaul is complete — engineered to curb >400 MB RAM ballooning and gradual slowdown, add full HTML5/MSE video playback and real-browser features, and keep the UI crisp and lightweight. Ready to build and benchmark on Raspberry Pi Zero 2 W.

## Target Environment

- Device: Raspberry Pi Zero 2 W Rev 1.0
- RAM: 512 MB physical (`425 MiB` visible to OS; `194 MiB` available idle on X11/Openbox; `zram0`: `850 MiB` `zstd`)
- OS: Raspbian GNU/Linux 13 (Trixie, Debian 13.6) — kernel `6.18.50+rpt-rpi-v7 armv7l`
- Architecture: ARM 32-bit `armhf` (`LONG_BIT=32`, foreign arch `arm64` untouched)
- CPU: BCM2710A1 (quad-core ARM Cortex-A53)
- Graphics stack: **X11 + Openbox** (`Xorg :0`), **Broadcom VC4 V3D 2.1** (Mesa `26.2.8`, OpenGL `2.1` / OpenGL ES `2.0`)

## Mandatory Stack

- C++17 (no external JSON/SQLite dependencies)
- Pure GTK4 (no `libadwaita`)
- WebKitGTK 6.0 (`2.48.0-1+rpi1` `armhf`)
- CMake (`3.31.6`) + Ninja (`-j1`) + `pkg-config`
- GTK CSS

Explicitly excluded: Electron, Chromium, QtWebEngine, embedded Chromium, custom browser engines. JavaScript remains **enabled**.

## Key Features (PiBrowse 1.0.0)

### Memory & Speed Engineering
- **Tight `WebKitMemoryPressureSettings`** on both `WebKitWebContext` (`180 MB` ceiling, conservative `0.35`, strict `0.55`, poll `3s`, `kill_threshold = 0.0`) and `WebKitNetworkSession` (`48 MB` ceiling) so WebKit aggressively runs GC and releases caches before hitting ZRAM thrashing.
- **Disabled Back/Forward page cache** (`enable-page-cache = FALSE`) and **`WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER`** to stop old DOM trees and decoded bitmaps from piling up past 400 MB over time.
- **Automatic background tab hibernation** (plus manual *Hibernate background tabs* button): sleeps idle background tabs (`120s`, cap `2` live web views, or immediately when system `MemAvailable < 115 MB`), protects audio-playing tabs (`♪`), and wakes hibernated tabs (`☾`) cleanly on click.
- **One-click *Clear memory cache*** and live `/proc` RAM pill (`XXM free`) updated every 3 seconds with zero subprocesses.
- **Native Ad & Tracker Shield** (`WebKitUserContentFilterStore`): compiled once and cached on disk, blocks common third-party ad/tracker domains with zero JavaScript overhead; toggleable in one click (`🛡`).
- **`MALLOC_ARENA_MAX=2`** in launcher and `.desktop` entry to limit 32-bit `armhf` glibc heap fragmentation.
- **Disabled software WebGL, WebRTC, media-stream, smooth scrolling, spell-check, and developer extras** to cut idle CPU redraw loops and RAM spikes.

### Video & Media Support
- HTML5 `<video>` / `<audio>` enabled (`enable-media = TRUE`).
- **Media Source Extensions (MSE)** enabled (`enable-mediasource = TRUE`) for streaming platforms.
- **Media Capabilities API** enabled (`enable-media-capabilities = TRUE`) and `enable-webaudio = TRUE`.
- **Site-specific quirks** enabled (`enable-site-specific-quirks = TRUE`).
- **User-gesture autoplay guard** (`media-playback-requires-user-gesture = TRUE`) stops background tabs from burning CPU.
- **Fullscreen video support** (`enter-fullscreen` / `leave-fullscreen` signals wired cleanly to hide/restore browser chrome).
- **Lite YouTube mode** (toggleable, default ON): rewrites `youtube.com` / `www.youtube.com` URLs to lightweight `m.youtube.com` while preserving path and query parameters.
- **Optional Mobile User-Agent** toggle in the RAM popover for lighter mobile layouts on heavy sites.

### Full Browser Experience (Minimal Chrome + macOS Style)
- Dark top tab bar (draggable on X11/Openbox) with red/yellow/green macOS window buttons, rounded tabs, lighter active tab, `+` button, `×` button, middle-click close, and horizontal scrolling.
- Blank white new-tab page (lazy-init pure GTK box — zero news, ads, or wallpapers, zero `WebKitWebProcess` overhead until navigation).
- Rounded address pill with HTTPS/HTTP security badge, **5 selectable search engines** (`DuckDuckGo Lite (HTML)`, `DuckDuckGo`, `Google`, `Brave Search`, `Wikipedia`), and bookmark star (`★`/`☆`).
- Back, Forward, Reload/Stop (`↻`/`✕`), thin 2px loading progress bar, subtle bottom-left link hover pill.
- **Bookmarks manager & toggleable Bookmarks bar** (`Ctrl+Shift+B`, `Ctrl+D`, plain TSV storage).
- **Browsing history** (`Ctrl+H`, capped at 300 entries, plain TSV storage, one-click clear).
- **Real file downloads** (`Ctrl+J`) via `WebKitDownload` to `~/Downloads` with filename sanitization, deduplication, progress bar, and cancel button.
- **Find in page** (`Ctrl+F`) using `WebKitFindController` (case-sensitive toggle, next/prev, `Esc` to close).
- **Page zoom** (`Ctrl+=`/`+`, `Ctrl+-`, `Ctrl+0`), **Fullscreen** (`F11`), **Reopen closed tab** (`Ctrl+Shift+T`).
- **Crash & TLS error safety**: static GTK recovery page on `web-process-terminated` (never auto-reloads) and strict TLS warning page on invalid certificates.
- **Keyboard shortcuts:** `Ctrl+T`, `Ctrl+W`, `Ctrl+Shift+T`, `Ctrl+L`, `Ctrl+R`/`F5`, `Esc`, `Ctrl+F`, `Ctrl+D`, `Ctrl+H`, `Ctrl+J`, `Ctrl+Shift+B`, `Ctrl+1..9`, `Ctrl+Tab`/`Ctrl+Shift+Tab`, `Alt+Left`/`Alt+Right`, `F11`, `Ctrl+=`/`-`/`0`.

## Project Structure

```text
PiBrowse/
├── CMakeLists.txt
├── README.md
├── ARCHITECTURE.md
├── ROADMAP.md
├── BENCHMARKS.md
├── CHANGELOG.md
├── PACKAGING.md
├── assets/
│   ├── pibrowse.desktop
│   └── style.css
├── docs/
│   ├── KNOWN_ISSUES.md
│   └── TECHNICAL_PROPOSALS.md
├── scripts/
│   ├── check_env.sh
│   └── run_pibrowse.sh
└── src/
    ├── main.cpp
    ├── browser_window.hpp / .cpp
    ├── tab_manager.hpp / .cpp
    ├── web_view.hpp / .cpp
    ├── storage.hpp / .cpp
    └── url_utils.hpp / .cpp
```

## Build & Run on Raspberry Pi Zero 2 W

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j1
DISPLAY=:0 ./scripts/run_pibrowse.sh "https://example.com"
```

Always pass **`-j1`** on Pi Zero 2 W to prevent OOM during compilation.

Optional launcher A/B flags:
- `--no-compositing` — enables `WEBKIT_DISABLE_COMPOSITING_MODE=1`
- `--allow-dmabuf` — leaves DMA-BUF renderer enabled

## Packaging (`.deb`)

See [PACKAGING.md](PACKAGING.md) for step-by-step `.deb` build and install instructions.

## Documentation

- [ARCHITECTURE.md](ARCHITECTURE.md) — V1.0 architecture & memory design
- [ROADMAP.md](ROADMAP.md) — 7-stage roadmap
- [BENCHMARKS.md](BENCHMARKS.md) — Verified Pi Zero 2 W measurements
- [CHANGELOG.md](CHANGELOG.md) — Change log
- [PACKAGING.md](PACKAGING.md) — Debian package (`.deb`) guide
- [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md) — Known issues and limitations
- [docs/TECHNICAL_PROPOSALS.md](docs/TECHNICAL_PROPOSALS.md) — Optimization proposals
