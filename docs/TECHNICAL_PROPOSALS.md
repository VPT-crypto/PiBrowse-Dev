# Technical Proposals & Optimizations

Proposals are documented here before implementation or A/B measurement on Raspberry Pi Zero 2 W.

---

## TP-01: Background Tab Hibernation
- **Problem:** Multiple live WebKit tabs rapidly exhaust `425 MiB` RAM.
- **Solution:** Sleep inactive background tabs (`> 120s`, `> 2` live tabs, or `MemAvailable < 115 MB`), keeping audio-playing tabs alive; restore on click.
- **Trade-offs:** Saves significant RAM; loses unsaved form/DOM state and reloads on wake.
- **Status:** **Implemented in 1.0.0** (toggleable, default ON). Pending Pi measurements.

## TP-02: Memory Pressure Limits & Cache Model Tuning
- **Problem:** Desktop WebKit defaults let RSS grow past `400 MB` before GC runs.
- **Solution:** Set `WebKitMemoryPressureSettings` (`180 MB` web / `48 MB` network), `WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER`, and `enable-page-cache = FALSE`.
- **Trade-offs:** Prevents ZRAM thrashing and progressive slowdown; slightly more CPU/network work on Back/Forward compared to full page cache.
- **Status:** **Implemented in 1.0.0**. Tune limits after Stage 6–7 measurements if needed.

## TP-03: Ephemeral Session / Disk Cache Cap
- **Problem:** Continuous disk cache writes on microSD can cause I/O stalls and card wear.
- **Solution:** Add optional ephemeral mode or automated cache size pruning on exit.
- **Trade-offs:** Less microSD wear; loses persistent cookies in ephemeral mode.
- **Status:** Proposed (one-click manual cache clear already available in 1.0.0).

## TP-04: Optimized Launcher Profile (`GSK_RENDERER` / `DMA-BUF` / `MALLOC_ARENA_MAX`)
- **Problem:** Default GTK 4.18 uses software Vulkan (`89,524 kB` PSS); WebKit DMA-BUF stalls at `96.6%` CPU on X11/VC4; glibc 32-bit multi-arena heaps fragment RAM.
- **Solution:** `GSK_RENDERER=cairo WEBKIT_DISABLE_DMABUF_RENDERER=1 GTK_A11Y=none MALLOC_ARENA_MAX=2` in `scripts/run_pibrowse.sh` and `assets/pibrowse.desktop`.
- **Status:** **Implemented** (with `--allow-dmabuf` and `--no-compositing` A/B flags).

## TP-05: `armhf` Cross-Compilation
- **Problem:** Native `-j1` builds on Pi Zero 2 W are slow.
- **Solution:** Build inside a matching Debian 13 Trixie `armhf` sysroot/container on a faster host.
- **Trade-offs:** Much faster builds; sysroot `t64` ABI sync complexity.
- **Status:** Proposed — not implemented.

## TP-06: Native Ad & Tracker Blocker (`WebKitUserContentFilterStore`)
- **Problem:** Third-party ad and analytics scripts bloat RAM/CPU while JS is enabled.
- **Solution:** Compiled native 31-rule JSON content filter cached on disk with one-click toolbar toggle (`🛡`).
- **Trade-offs:** Lower RAM/CPU and faster loads; rare chance of breaking a site requiring a blocked tracker (one-click disable).
- **Status:** **Implemented in 1.0.0**. Can later expand rules optionally from a user file.

## TP-07: Bookmarks, History, Downloads & Find-in-Page
- **Problem:** Early builds felt bare compared to a real daily-use browser.
- **Solution:** Lightweight plain-text TSV bookmarks/history (zero SQLite), `WebKitDownload` to `~/Downloads`, and `WebKitFindController` bar.
- **Status:** **Implemented in 1.0.0**.

## TP-08: A/B Test `WEBKIT_DISABLE_COMPOSITING_MODE=1` & Video Codec Acceleration
- **Problem:** Heavy video playback (YouTube) initializes slowly on Cortex-A53 under Cairo + software blit.
- **Solution:** Compare default vs `--no-compositing` flag in `scripts/run_pibrowse.sh`; verify installed GStreamer plugins (`gstreamer1.0-plugins-good/bad`, `gstreamer1.0-libav`, `v4l2codecs`); test `m.youtube.com` at 360p/480p.
- **Status:** **Ready for Stage 7 A/B testing**. Optional future enhancement: user-triggered external `mpv` handoff button if desired.

## TP-09: User-Configurable Filter Lists & Session Restore
- **Problem:** Power users may want custom filter rules or automatic tab restoration after restart.
- **Solution:** Load optional `~/.config/pibrowse/adblock.json` and save open tab URLs on clean exit in plain text.
- **Trade-offs:** Low complexity; must keep cold start fast and avoid restoring heavy tabs eagerly (restore as hibernated `☾` tabs!).
- **Status:** Proposed for 1.1+.
