# Known Issues & Risks

Tracks real hardware constraints, resolved bugs, and known limitations for **PiBrowse 1.0.0**.

## 1. Very Low Usable RAM (`425 MiB` total / `118–194 MiB` free)
- **Severity:** High
- **Context:** Idle X11/Openbox leaves `194 MiB` free. Pre-overhaul Stage 4 dropped to `118 MiB` free with one GitHub tab and climbed past `400 MB` during longer browsing sessions.
- **Mitigation in 1.0.0:** `WebKitMemoryPressureSettings` (`180 MB` web / `48 MB` network), `WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER`, `enable-page-cache = FALSE`, auto/manual background tab hibernation, native ad/tracker shield, `MALLOC_ARENA_MAX=2`, and one-click *Clear memory cache*. Requires fresh Pi measurements in `BENCHMARKS.md`.

## 2. Heavy Video Sites (`youtube.com`) on Cortex-A53
- **Severity:** High
- **Context:** Desktop `youtube.com` Polymer JS and software video decoding without hardware GLES 3.0 / DMA-BUF strain the quad-core Cortex-A53 CPU and RAM.
- **Mitigation in 1.0.0:** Enabled HTML5 media, MSE, Media Capabilities, WebAudio, fullscreen video callbacks, and toggleable **Lite YouTube** (`m.youtube.com`, ON by default) plus optional **Mobile User-Agent**. Actual smoothness depends on installed GStreamer plugins (`gstreamer1.0-plugins-good/bad`, `gstreamer1.0-libav`) and video resolution (360p/480p recommended).

## 3. GTK 4.18 Software Vulkan Fallback & WebKitGTK 2.48 DMA-BUF Hang
- **Severity:** High (**mitigated in launcher & `.desktop`**)
- **Context:** `VC4 V3D 2.1` exposes OpenGL `2.1` / GLES `2.0`, so GTK 4.18 falls back to software Vulkan (`libvulkan_lvp.so`, `89,524 kB` PSS). Without `WEBKIT_DISABLE_DMABUF_RENDERER=1`, `example.com` stayed at `96.6%` CPU after 8 seconds.
- **Mitigation:** `scripts/run_pibrowse.sh` and `assets/pibrowse.desktop` set `GSK_RENDERER=cairo`, `WEBKIT_DISABLE_DMABUF_RENDERER=1`, `GTK_A11Y=none`, and `MALLOC_ARENA_MAX=2`. Use `--allow-dmabuf` or `--no-compositing` to A/B test.

## 4. 32-bit `armhf` & `time64` (`t64`) ABI
- **Severity:** Medium–High
- **Mitigation:** Preserve Debian/Raspbian 13 Trixie `pkg-config` and system compiler flags; do not override `CPPFLAGS` or enable LTO.

## 5. Sandbox (`bwrap` / `xdg-dbus-proxy`)
- **Severity:** Info (**verified working**)
- **Details:** Runs cleanly out of the box (2 `bwrap` processes, `~262–263 kB` PSS). `GTK_A11Y=none` silences UI accessibility bus warnings.

## 6. Build-Time OOM Risk on Pi
- **Severity:** High
- **Mitigation:** Always compile with `cmake --build build -j1` in `Release` mode (never parallel `ninja` defaults or LTO).

## 7. No Local Linux GTK4 Toolchain on Windows Host
- **Severity:** Info
- **Details:** PiBrowse 1.0.0 source was written and statically reviewed on Windows; compilation and runtime verification must be run on Raspberry Pi Zero 2 W.

## 8. Out-of-Scope for 1.0.0
- Browser extensions, cloud sync, multi-profile workspaces, DRM/EME streaming (Widevine), and built-in DevTools (`enable-developer-extras = FALSE`).
