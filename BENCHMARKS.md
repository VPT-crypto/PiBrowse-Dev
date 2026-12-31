# Kết quả đo hiệu năng (BENCHMARKS)

> **Nguyên tắc bắt buộc:** Tuyệt đối **không** đưa số liệu giả định hoặc ước lượng chưa đo. Tất cả các chỉ số dưới đây phải được thu thập trực tiếp trên **Raspberry Pi Zero 2 W (512 MB RAM, Raspberry Pi OS Trixie `armhf`)**.

## Thông tin cấu hình đo (đã thu thập từ `scripts/check_env.sh`, chưa chạy đo PiBrowse)

| Thông số | Giá trị thực tế |
| --- | --- |
| Ngày kiểm tra môi trường | `2026-12-31` |
| Thiết bị / Bo mạch | `Raspberry Pi Zero 2 W Rev 1.0` |
| Hệ điều hành / Phiên bản nhân (Kernel) | `Raspbian GNU/Linux 13 (trixie)`, `13.6` / `6.18.50+rpt-rpi-v7 armv7l` |
| Kiến trúc (`dpkg --print-architecture` / `LONG_BIT`) | `armhf` / `32` (foreign arch: `arm64`) |
| Tổng RAM vật lý / Swap / ZRAM | `425 MiB` total (`194 MiB` available nền X11/Openbox) / `zram0: 850 MiB (zstd)`, used `536K` |
| Display server / Compositor | `X11 + Openbox` (`Xorg :0`, `lxde-rc.xml`) |
| GPU / Driver | `Broadcom VC4 V3D 2.1`, Mesa `26.2.8-1~bpo13+0~rpt1` (nâng từ `26.2.2` khi cài `-dev`, OpenGL `2.1` / OpenGL ES `2.0`) |
| Phiên bản GTK4 (`libgtk-4-1` / `libgtk-4-dev`) | `4.18.6+ds-2` (`armhf`) — đã cài |
| Phiên bản WebKitGTK (`libwebkitgtk-6.0-4` / `-dev`) | `2.48.0-1+rpi1` (`armhf`) — đã cài |
| CMake | `3.31.6-2+rpi1` (`armhf`) — đã cài |
| Biến môi trường đồ họa (`GSK_RENDERER`, `WEBKIT_*`) | Stage 2: mặc định vs `GSK_RENDERER=cairo`; Stage 3: `GSK_RENDERER=cairo` + WebKit mặc định (`selftest`) vs `WEBKIT_DISABLE_DMABUF_RENDERER=1` (`example.com`) |
| Commit Git của PiBrowse | Nhánh `develop` (sau `d8cc03d`, gồm mã PoC Giai đoạn 3 `CMakeLists.txt` + `src/main.cpp`) |
| Chế độ build (`Release` / cờ build) | `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j1` |

## Kết quả đo Giai đoạn 2 — Cửa sổ GTK4 tối giản (chưa có WebKitGTK)

Đo ngày `2026-12-31` trên `Raspberry Pi Zero 2 W Rev 1.0`, `DISPLAY=:0`, `GTK_A11Y=none`, `GSK_DEBUG=renderer`, sau 4 giây kể từ khi khởi chạy (`smaps_rollup` + `ps`):

| Chế độ renderer | Renderer thực tế | RSS (kB) | PSS (kB) | Pss_Anon / Private_Dirty (kB) | Pss_File (kB) | VSZ (kB) | %CPU (4s đầu) | Ghi chú |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Mặc định | `GskVulkanRenderer` | `99,924` | `89,524` | `22,036` / `22,248` | `66,516` | `451,892` | `25.2%` | GTK4 báo không tạo được GL context → fallback Vulkan phần mềm (`libvulkan_lvp.so` + `mesa_shader_cache`) |
| `GSK_RENDERER=cairo` | `GskCairoRenderer` | `67,560` | `57,999` | `9,548` / `9,548` | `48,451` | `276,876` | `16.4%` | Không nạp `libvulkan_lvp.so` và `mesa_shader_cache` (vẫn map `libLLVM.so.19.1` và `libvulkan.so.1.4.309` gián tiếp) |

> **Chênh lệch thực đo (`cairo` so với `default`):** RSS giảm **`32,364 kB` (-32.4%)**, PSS giảm **`31,525 kB` (-35.2%)**, Private_Dirty giảm **`12,700 kB` (-57.1%)**, VSZ giảm **`175,016 kB` (-38.7%)**, %CPU (4s đầu) giảm từ `25.2%` xuống `16.4%`.

## Kết quả đo Giai đoạn 3 — PoC WebKitGTK 6.0 tối thiểu

Đo ngày `2026-12-31` trên `Raspberry Pi Zero 2 W Rev 1.0`, `DISPLAY=:0`, `GTK_A11Y=none`, `GSK_RENDERER=cairo`, biên dịch bằng `GNU 14.2.0` (`-j1`, `Release`, 0 cảnh báo/0 lỗi):

### Kịch bản 1: `selftest` (HTML + JS nội bộ, `cairo` + WebKit mặc định)
- Log: `Disabled hardware acceleration because GTK failed to initialize GL: Unable to create a GL context.`; `Can't connect to a11y bus` (từ tiến trình sandbox `process:2`); `load-changed`: `STARTED` → `COMMITTED` → `FINISHED` (`uri=about:blank`); `title: JS_OK`.

| Tiến trình | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` (UI) | `4783` | `96,400` | `51,968` | `16,108` | `502,560` | `14.4%` |
| `WebKitNetworkPr` | `4793` | `36,808` | `15,728` | `5,956` | `301,492` | `5.0%` |
| `bwrap` (2 tiến trình) | `4805`/`4806` | — | `120` + `142` (`262`) | `48` + `80` (`128`) | — | — |
| `WebKitWebProces` | `4807` | `114,204` | `70,371` | `14,584` | `489,176` | `24.4%` |
| **Tổng cộng (5 tiến trình)** | — | — | **`138,329` (~135.1 MiB)** | **`36,776` (~35.9 MiB)** | — | — |

- `free -m`: `Mem: 425 total, 217 used, 85 free, 182 buff/cache, 207 available` | `Swap (zram0): 849 total, 82 used, 767 free`.

### Kịch bản 2: `https://example.com` (`cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1`)
- Log: Không còn cảnh báo GL/HW acceleration; `Can't connect to a11y bus` (từ `process:2`); `load-changed`: `STARTED` → `COMMITTED` → `FINISHED` (`uri=https://example.com/`); `title: Example Domain`.

| Tiến trình | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` (UI) | `4899` | `102,636` | `55,186` | `20,876` | `510,088` | `37.5%` |
| `WebKitNetworkPr` | `4908` | `53,152` | `26,687` | `13,384` | `353,544` | `11.9%` |
| `bwrap` (2 tiến trình) | `4915`/`4916` | — | `120` + `143` (`263`) | `48` + `80` (`128`) | — | — |
| `WebKitWebProces` | `4918` | `124,588` | `77,106` | `15,080` | `498,756` | `39.4%` |
| **Tổng cộng (5 tiến trình)** | — | — | **`159,242` (~155.5 MiB)** | **`49,468` (~48.3 MiB)** | — | — |

- `free -m`: `Mem: 425 total, 225 used, 88 free, 170 buff/cache, 199 available` | `Swap (zram0): 849 total, 92 used, 757 free`.

### Kịch bản 3 (A/B): `https://example.com` (`cairo` + WebKit mặc định, không tắt DMA-BUF)
- Sau `8` giây: **chưa hoàn tất tải trang** (chưa in `load-changed` hay `title`), chỉ có cảnh báo `Disabled hardware acceleration because GTK failed to initialize GL: Unable to create a GL context.` và `WebKitWebProcess` kẹt ở **`96.6%` CPU** (tổng PSS tạm `107,557 kB`, chưa tải xong nội dung).

| Tiến trình | PID | RSS (kB) | PSS (kB) | Private_Dirty (kB) | VSZ (kB) | %CPU |
| --- | --- | --- | --- | --- | --- | --- |
| `pibrowse` (UI) | `5014` | `89,256` | `46,969` | `6,796` | `484,376` | `16.2%` |
| `WebKitNetworkPr` | `5023` | `47,512` | `24,137` | `10,396` | `337,152` | `15.0%` |
| `bwrap` (4 tiến trình lúc khởi tạo) | `5029`/`5030`/`5034`/`5036` | — | `96`+`107`+`112`+`123` (`438`) | `20`+`44`+`36`+`60` (`160`) | — | `0.0%` |
| `WebKitWebProces` | `5038` | `72,448` | `36,013` | `12,224` | `408,840` | **`96.6%`** |

- `free -m`: `Mem: 425 total, 199 used, 83 free, 200 buff/cache, 225 available` | `Swap (zram0): 849 total, 108 used, 741 free`.

> **Kết luận A/B sơ bộ (1 lượt đo/chế độ):** Trên Pi Zero 2 W (`X11 + Openbox`, `VC4 V3D 2.1`), tổ hợp **`GSK_RENDERER=cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1`** tải hoàn tất `https://example.com` (`title: Example Domain`), trong khi **không** tắt DMA-BUF thì sau 8s `WebKitWebProcess` vẫn ở `96.6%` CPU và chưa ra `load-changed`. Tiếp tục dùng cặp biến này trong script launcher (`TP-04`) khi thử nghiệm Giai đoạn 4+.

## Bảng kết quả đo dự kiến (toàn bộ trình duyệt V1 — Giai đoạn 6–7)

Đo bằng các chỉ số tách biệt theo tiến trình (`PiBrowse`, `WebKitWebProcess`, `WebKitNetworkProcess`) để phản ánh đúng bộ nhớ thực dùng (ưu tiên PSS/USS qua `/proc/<pid>/smaps_rollup` nếu có, bên cạnh RSS).

| Kịch bản đo | RSS UI (MB) | PSS WebProcess (MB) | PSS NetworkProcess (MB) | Tổng RAM hệ thống dùng (MB) | CPU trung bình (%) | Thời gian tải (s) | Ghi chú |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Hệ thống nền (chưa mở PiBrowse) | — | — | — | — | — | — | — |
| Vừa khởi động (1 tab trắng) | — | — | — | — | — | — | — |
| Mở thêm 2 tab trắng chờ (tổng 3 tab trắng) | — | — | — | — | — | — | Kiểm chứng hiệu quả lazy-init |
| 1 tab trang HTML tĩnh nhẹ | — | — | — | — | — | — | — |
| 1 tab website có JavaScript vừa | — | — | — | — | — | — | — |
| 2 tab website khác domain cùng lúc | — | — | — | — | — | — | — |
| Sau khi đóng 10 lượt tab liên tiếp | — | — | — | — | — | — | Kiểm tra rò rỉ RAM |

## Lịch sử thay đổi hiệu năng

- **`2026-12-31` (Giai đoạn 2 — chỉ GTK4):** Phát hiện chế độ mặc định chọn `GskVulkanRenderer` trên `libvulkan_lvp.so` (Lavapipe/LLVM phần mềm) tiêu tốn `89,524 kB` PSS; chuyển thử sang `GSK_RENDERER=cairo` giảm còn `57,999 kB` PSS (-35.2%).
- **`2026-12-31` (Giai đoạn 3 — PoC WebKitGTK 6.0):** Nhúng `WebKitWebView` với `GSK_RENDERER=cairo` thành công (`title: JS_OK` ở `selftest`, `title: Example Domain` ở `https://example.com`), sandbox `bwrap` hoạt động sạch. Tổng PSS 5 tiến trình là `138,329 kB` (~135.1 MiB) cho `selftest` và `159,242 kB` (~155.5 MiB) cho `example.com`; `zram0` tăng lên `82–92 MiB` used. Tiến trình UI `pibrowse` chỉ tốn `~52–55 MB` PSS (tương đương GTK4 thuần Giai đoạn 2).
