# Roadmap

PiBrowse follows a 7-stage engineering process targeting **Raspberry Pi Zero 2 W (512 MB RAM, `armhf`)**.

| Stage | Description | Status | Summary / Next Gate |
| --- | --- | --- | --- |
| 1 | Environment & library verification | **Done** | Verified Raspbian 13 Trixie `armhf`, `X11 + Openbox`, `VC4 V3D 2.1`, `bwrap`; installed `cmake 3.31.6`, `gtk4 4.18.6`, `webkitgtk-6.0 2.48.0`. |
| 2 | First GTK4 window | **Done** | Measured `GskVulkanRenderer` (`89,524 kB` PSS) vs `GSK_RENDERER=cairo` (`57,999 kB` PSS, -35.2%). |
| 3 | WebKitGTK 6.0 integration PoC | **Done** | Verified JS (`JS_OK`), `bwrap` sandbox, and A/B `example.com` (`DISABLE_DMABUF_RENDERER=1` required on X11/VC4). |
| 4 | Initial PiBrowse UI & `.deb` guide | **Done** | Chrome + macOS minimal chrome and `PACKAGING.md`. Observed >400 MB RAM growth on heavy browsing without caps. |
| 5 | PiBrowse 1.0.0 full overhaul | **Code complete (awaiting Pi build)** | Memory pressure caps, disabled page cache, `DOCUMENT_VIEWER` cache model, auto/manual tab hibernation, native ad/tracker shield, HTML5/MSE video + Lite YouTube, downloads, bookmarks, history, find-in-page, zoom, shortcuts, TLS/crash safety. |
| 6 | Real hardware validation on Pi Zero 2 W | **Ready** | Compile `-j1` (`Release`), test multi-tab stability, `m.youtube.com` video playback, downloads, 10x navigation & tab cycles, build `.deb` `1.0.0`. |
| 7 | Benchmarking & iterative tuning | Pending | Populate `BENCHMARKS.md` with 1.0.0 measurements; A/B test `--no-compositing`, `MALLOC_ARENA_MAX`, and GStreamer codec packages; review `docs/TECHNICAL_PROPOSALS.md`. |

## Guardrails

- Always verify real runtime numbers on Pi Zero 2 W; never fabricate benchmarks.
- Ask before installing/removing system packages, changing Pi OS config (ZRAM/swap/GPU), pushing to GitHub, or merging into `main`.
- Keep JavaScript enabled and the New Tab page blank white.
