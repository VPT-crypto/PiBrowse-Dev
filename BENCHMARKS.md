# Benchmark results (BENCHMARKS)

> **Mandatory rule:** Absolutely **do not** include assumed numbers or unmeasured estimates. All metrics below must be collected directly on the **Raspberry Pi Zero 2 W (512 MB RAM, Raspberry Pi OS Trixie `armhf`)**.

## Measurement configuration info (collected from `scripts/check_env.sh`)

| Parameter | Actual value |
| --- | --- |
| Environment check date | `2026-12-31` |
| Device / Board | `Raspberry Pi Zero 2 W Rev 1.0` |
| OS / Kernel version | `Raspbian GNU/Linux 13 (trixie)`, `13.6` / `6.18.50+rpt-rpi-v7 armv7l` |
| Architecture (`dpkg --print-architecture` / `LONG_BIT`) | `armhf` / `32` (foreign arch: `arm64`) |
| Total physical RAM / Swap / ZRAM | `425 MiB` total (`118 MiB` available with 1 GitHub tab open) / `zram0: 850 MiB (zstd)`, DATA `128.8 MiB`, COMPR `31.9 MiB` |
| Display server / Compositor | `X11 + Openbox` (`Xorg :0`, `lxde-rc.xml`) |
| GPU / Driver | `Broadcom VC4 V3D 2.1`, Mesa `26.2.8-1~bpo13+0~rpt1`, OpenGL `2.1` / OpenGL ES `2.0` |
| GTK4 version (`libgtk-4-1` / `libgtk-4-dev`) | `4.18.6+ds-2` (`armhf`) — installed |
| WebKitGTK version (`libwebkitgtk-6.0-4` / `-dev`) | `2.48.0-1+rpi1` (`armhf`) — installed |
| CMake | `3.31.6-2+rpi1` (`armhf`) — installed |
| Graphics environment variables (`GSK_RENDERER`, `WEBKIT_*`) | Stage 2: default vs `GSK_RENDERER=cairo`; Stage 3: `GSK_RENDERER=cairo` + default WebKit (`selftest`) vs `WEBKIT_DISABLE_DMABUF_RENDERER=1` (`example.com`); Stage 4: `GSK_RENDERER=cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1` + `WEBKIT_DISABLE_COMPOSITING_MODE=1` |
| PiBrowse Git commit | `main` (after Phase 4 UI commit) |
| Build mode (`Release` / build flags) | `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j1` |

## Stage 2 results — Minimal GTK4 window (no WebKitGTK yet)

Measured on `2026-12-31` on `Raspberry Pi Zero 2 W Rev 1.0`, `DISPLAY=:0`, `GTK_A11Y=none`, `GSK_DEBUG=renderer`, 4 seconds after launch (`smaps_rollup` + `ps`):

| Renderer mode | Actual renderer | RSS (kB) | PSS (kB) | Pss_Anon / Private_Dirty (kB) | Pss_File (kB) | VSZ (kB) | %CPU (first 4s) | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Default | `GskVulkanRenderer` | `99,924` | `89,524` | `22,036` / `22,248` | `66,516` | `451,892` | `25.2%` | GTK4 reports it cannot create a GL context → software Vulkan fallback (`libvulkan_lvp.so` + `mesa_shader_cache`) |
| `GSK_RENDERER=cairo` | `GskCairoRenderer` | `67,560` | `57,999` | `9,548` / `9,548` | `48,451` | `276,876` | `16.4%` | Does not load `libvulkan_lvp.so` or `mesa_shader_cache` (still maps `libLLVM.so.19.1` and `libvulkan.so.1.4.309` indirectly) |

> **Measured difference (`cairo` vs `default`):** RSS down `32,364 kB` (-32.4%), PSS down `31,525 kB` (-35.2%), Private_Dirty down `12,700 kB` (-57.1%), VSZ down `175,016 kB` (-38.7%), %CPU (first 4s) down from `25.2%` to `16.4%`.

## Stage 3 results — Minimal WebKitGTK 6.0 PoC

Measured on `2026-12-31` on `Raspberry Pi Zero 2 W Rev 1.0`, `DISPLAY=:0`, `GTK_A11Y=none`, `GSK_RENDERER=cairo`, compiled with `GNU 14.2.0` (`-j1`, `Release`, 0 warnings/0 errors):

### Scenario 1: `selftest` (internal HTML + JS, `cairo` + default WebKit)
- Log: `Disabled hardware acceleration because GTK failed to initialize GL: Unable to create a GL context.`; `Can't connect to a11y bus` (from sandbox process `process:2`); `load-changed`: `STARTED` → `COMMITTED` → `FINISHED` (`uri=about:blank`); `title: JS_OK`.

| Process | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` (UI) | `4783` | `96,400` | `51,968` | `16,108` | `502,560` | `14.4%` |
| `WebKitNetworkPr` | `4793` | `36,808` | `15,728` | `5,956` | `301,492` | `5.0%` |
| `bwrap` (2 processes) | `4805`/`4806` | — | `120` + `142` (`262`) | `48` + `80` (`128`) | — | — |
| `WebKitWebProces` | `4807` | `114,204` | `70,371` | `14,584` | `489,176` | `24.4%` |
| **Total (5 processes)** | — | — | **`138,329` (~135.1 MiB)** | **`36,776` (~35.9 MiB)** | — | — |

- `free -m`: `Mem: 425 total, 217 used, 85 free, 182 buff/cache, 207 available` | `Swap (zram0): 849 total, 82 used, 767 free`.

### Scenario 2: `https://example.com` (`cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1`)
- Log: No more GL/HW acceleration warnings; `Can't connect to a11y bus` (from `process:2`); `load-changed`: `STARTED` → `COMMITTED` → `FINISHED` (`uri=https://example.com/`); `title: Example Domain`.

| Process | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` (UI) | `4899` | `102,636` | `55,186` | `20,876` | `510,088` | `37.5%` |
| `WebKitNetworkPr` | `4908` | `53,152` | `26,687` | `13,384` | `353,544` | `11.9%` |
| `bwrap` (2 processes) | `4915`/`4916` | — | `120` + `143` (`263`) | `48` + `80` (`128`) | — | — |
| `WebKitWebProces` | `4918` | `124,588` | `77,106` | `15,080` | `498,756` | `39.4%` |
| **Total (5 processes)** | — | — | **`159,242` (~155.5 MiB)** | **`49,468` (~48.3 MiB)** | — | — |

- `free -m`: `Mem: 425 total, 225 used, 88 free, 170 buff/cache, 199 available` | `Swap (zram0): 849 total, 92 used, 757 free`.

### Scenario 3 (A/B): `https://example.com` (`cairo` + default WebKit, DMA-BUF not disabled)
- After `8` seconds: **page load not yet finished** (no `load-changed` or `title` printed), only the warning `Disabled hardware acceleration because GTK failed to initialize GL: Unable to create a GL context.` and `WebKitWebProcess` stuck at **`96.6%` CPU** (temporary total PSS `107,557 kB`, content not loaded yet).

| Process | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` (UI) | `5014` | `89,256` | `46,969` | `6,796` | `484,376` | `16.2%` |
| `WebKitNetworkPr` | `5023` | `47,512` | `24,137` | `10,396` | `337,152` | `15.0%` |
| `bwrap` (4 processes at init) | `5029`/`5030`/`5034`/`5036` | — | `96`+`107`+`112`+`123` (`438`) | `20`+`44`+`36`+`60` (`160`) | — | `0.0%` |
| `WebKitWebProces` | `5038` | `72,448` | `36,013` | `12,224` | `408,840` | **`96.6%`** |

- `free -m`: `Mem: 425 total, 199 used, 83 free, 200 buff/cache, 225 available` | `Swap (zram0): 849 total, 108 used, 741 free`.

> **Preliminary A/B conclusion (1 run per mode):** On Pi Zero 2 W (`X11 + Openbox`, `VC4 V3D 2.1`), the combination **`GSK_RENDERER=cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1`** finishes loading `https://example.com` (`title: Example Domain`), whereas **without** disabling DMA-BUF, after 8s `WebKitWebProcess` is still at `96.6%` CPU and has not emitted `load-changed`. Continue using this variable pair in the launcher script (`TP-04`) for Phase 4+ experiments.

## Stage 4 results — PiBrowse UI with GTK4 + CSS + WebKitGTK 6.0

Measured on `2027-01-01` on `Raspberry Pi Zero 2 W Rev 1.0`, `X11 + Openbox`, `DISPLAY=:0`, launched with:

```bash
GSK_RENDERER=cairo \
WEBKIT_DISABLE_DMABUF_RENDERER=1 \
WEBKIT_DISABLE_COMPOSITING_MODE=1 \
pibrowse
