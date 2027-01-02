# Benchmark Results (BENCHMARKS)

> **Mandatory rule:** Never include fabricated numbers or unmeasured estimates. Every value below was collected directly on **Raspberry Pi Zero 2 W (512 MB RAM, Raspbian 13 Trixie `armhf`)**.

## Test Hardware & Software

| Parameter | Actual Value |
| --- | --- |
| Environment check date | `2026-12-31` |
| Device / Board | `Raspberry Pi Zero 2 W Rev 1.0` |
| OS / Kernel | `Raspbian GNU/Linux 13 (trixie)`, `13.6` / `6.18.50+rpt-rpi-v7 armv7l` |
| Architecture (`dpkg --print-architecture` / `LONG_BIT`) | `armhf` / `32` (foreign arch: `arm64`) |
| RAM / ZRAM | `425 MiB` total (`194 MiB` available idle on X11/Openbox; `118 MiB` available with 1 GitHub tab in Stage 4) / `zram0: 850 MiB (zstd)` |
| Display / Compositor | `X11 + Openbox` (`Xorg :0`, `lxde-rc.xml`) |
| GPU / Driver | `Broadcom VC4 V3D 2.1`, Mesa `26.2.8-1~bpo13+0~rpt1`, OpenGL `2.1` / OpenGL ES `2.0` |
| GTK4 (`libgtk-4-1` / `-dev`) | `4.18.6+ds-2` (`armhf`) |
| WebKitGTK (`libwebkitgtk-6.0-4` / `-dev`) | `2.48.0-1+rpi1` (`armhf`) |
| CMake / Build | `3.31.6-2+rpi1` (`armhf`), `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j1` |

## Stage 2 — Minimal GTK4 Window (No WebKitGTK)

Measured `2026-12-31`, `DISPLAY=:0`, `GTK_A11Y=none`, `GSK_DEBUG=renderer`, 4 seconds after launch (`smaps_rollup` + `ps`):

| Mode | Actual Renderer | RSS (kB) | PSS (kB) | Pss_Anon / Private_Dirty (kB) | Pss_File (kB) | VSZ (kB) | %CPU (first 4s) | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Default | `GskVulkanRenderer` | `99,924` | `89,524` | `22,036` / `22,248` | `66,516` | `451,892` | `25.2%` | GL context creation failed -> software Vulkan fallback (`libvulkan_lvp.so` + `mesa_shader_cache`) |
| `GSK_RENDERER=cairo` | `GskCairoRenderer` | `67,560` | `57,999` | `9,548` / `9,548` | `48,451` | `276,876` | `16.4%` | Skips `libvulkan_lvp.so` and `mesa_shader_cache` |

> **Delta (`cairo` vs `default`):** RSS `-32,364 kB` (-32.4%), PSS `-31,525 kB` (-35.2%), `Private_Dirty` `-12,700 kB` (-57.1%), VSZ `-175,016 kB` (-38.7%), %CPU `25.2%` -> `16.4%`.

## Stage 3 — Minimal WebKitGTK 6.0 PoC

Measured `2026-12-31`, `DISPLAY=:0`, `GTK_A11Y=none`, `GSK_RENDERER=cairo`, compiled with `GNU 14.2.0` (`-j1`, `Release`, 0 warnings/0 errors):

### Scenario 1: `selftest` (inline HTML + JS, `cairo` + default WebKit)
- Result: `load-changed`: `STARTED` -> `COMMITTED` -> `FINISHED` (`about:blank`), `title: JS_OK`.

| Process | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` | `4783` | `96,400` | `51,968` | `16,108` | `502,560` | `14.4%` |
| `WebKitNetworkPr` | `4793` | `36,808` | `15,728` | `5,956` | `301,492` | `5.0%` |
| `bwrap` (x2) | `4805`/`4806` | — | `120` + `142` (`262`) | `48` + `80` (`128`) | — | — |
| `WebKitWebProces` | `4807` | `114,204` | `70,371` | `14,584` | `489,176` | `24.4%` |
| **Total (5 procs)** | — | — | **`138,329` (~135.1 MiB)** | **`36,776` (~35.9 MiB)** | — | — |

- `free -m`: `Mem: 425 total, 217 used, 85 free, 182 buff/cache, 207 available` | `Swap (zram0): 849 total, 82 used, 767 free`.

### Scenario 2: `https://example.com` (`cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1`)
- Result: `load-changed`: `STARTED` -> `COMMITTED` -> `FINISHED` (`https://example.com/`), `title: Example Domain`.

| Process | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` | `4899` | `102,636` | `55,186` | `20,876` | `510,088` | `37.5%` |
| `WebKitNetworkPr` | `4908` | `53,152` | `26,687` | `13,384` | `353,544` | `11.9%` |
| `bwrap` (x2) | `4915`/`4916` | — | `120` + `143` (`263`) | `48` + `80` (`128`) | — | — |
| `WebKitWebProces` | `4918` | `124,588` | `77,106` | `15,080` | `498,756` | `39.4%` |
| **Total (5 procs)** | — | — | **`159,242` (~155.5 MiB)** | **`49,468` (~48.3 MiB)** | — | — |

- `free -m`: `Mem: 425 total, 225 used, 88 free, 170 buff/cache, 199 available` | `Swap (zram0): 849 total, 92 used, 757 free`.

### Scenario 3 (A/B): `https://example.com` (`cairo` + default WebKit, DMA-BUF enabled)
- After 8 seconds: **did not finish loading** (no `load-changed` or `title`); `WebKitWebProcess` stuck at **`96.6%` CPU**.

| Process | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` | `5014` | `89,256` | `46,969` | `6,796` | `484,376` | `16.2%` |
| `WebKitNetworkPr` | `5023` | `47,512` | `24,137` | `10,396` | `337,152` | `15.0%` |
| `bwrap` (x4 startup) | `5029`/`5030`/`5034`/`5036` | — | `438` | `160` | — | `0.0%` |
| `WebKitWebProces` | `5038` | `72,448` | `36,013` | `12,224` | `408,840` | **`96.6%`** |

- `free -m`: `Mem: 425 total, 199 used, 83 free, 200 buff/cache, 225 available` | `Swap (zram0): 849 total, 108 used, 741 free`.

## Stage 4 Observations (Pre-Overhaul)

- Recorded `2027-01-01` with `GSK_RENDERER=cairo WEBKIT_DISABLE_DMABUF_RENDERER=1 WEBKIT_DISABLE_COMPOSITING_MODE=1`:
  - Opening 1 GitHub tab left `118 MiB` available out of `425 MiB` (`zram0`: `DATA 128.8 MiB`, `COMPR 31.9 MiB`).
- User reported subsequent real-world browsing climbed past `400 MB` RAM and slowed down over time (no memory pressure caps, page cache enabled, no background hibernation, no ad/tracker filter).

## Pending Measurements — PiBrowse 1.0.0

| Scenario | UI PSS (MB) | WebProcess PSS (MB) | NetworkProcess PSS (MB) | System Free (MB) | Avg CPU (%) | Load Time (s) | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Idle desktop (baseline) | — | — | — | — | — | — | |
| Fresh launch (1 blank tab) | — | — | — | — | — | — | |
| 3 blank tabs (lazy-init) | — | — | — | — | — | — | |
| `https://example.com` (shield ON) | — | — | — | — | — | — | |
| GitHub / JS-heavy page (shield ON) | — | — | — | — | — | — | Compare vs Stage 4 (`118 MiB` free) |
| `m.youtube.com` video playback | — | — | — | — | — | — | Verify MSE + fullscreen |
| After 10 consecutive navigations | — | — | — | — | — | — | Verify memory cap & no progressive slowdown |
| After 10 tab open/close cycles | — | — | — | — | — | — | Leak check |
| A/B `--no-compositing` vs default | — | — | — | — | — | — | Scroll & video responsiveness |

## Performance Change Log

- **`2026-12-31` (Stage 2):** Switched UI renderer from `GskVulkanRenderer` (`89,524 kB` PSS) to `GSK_RENDERER=cairo` (`57,999 kB` PSS, -35.2%).
- **`2026-12-31` (Stage 3):** Verified `GSK_RENDERER=cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1` finishes `example.com` (`159,242 kB` total PSS).
- **`2027-01-01` (Stage 4):** Observed `118 MiB` free with 1 GitHub tab; subsequent browsing exceeded `400 MB` RAM without memory caps or tab hibernation.
- **`2027-01-03` (1.0.0 overhaul):** Added `WebKitMemoryPressureSettings` (`180 MB` web / `48 MB` network), disabled page cache, `DOCUMENT_VIEWER` cache model, auto/manual tab hibernation, native ad/tracker `WebKitUserContentFilterStore`, `MALLOC_ARENA_MAX=2`, and HTML5/MSE video + Lite YouTube support *(awaiting real Pi measurements)*.
