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
| GPU / Driver | `Broadcom VC4 V3D 2.1`, Mesa `26.2.2-1~bpo13+0~rpt1` (OpenGL `2.1` / OpenGL ES `2.0`) |
| Phiên bản GTK4 (`libgtk-4-1`) | `4.18.6+ds-2` (`armhf`) — chưa cài `-dev` |
| Phiên bản WebKitGTK (`libwebkitgtk-6.0-4`) | `2.48.0-1+rpi1` (`armhf`) — chưa cài `-dev` |
| Biến môi trường đồ họa (`GSK_RENDERER`, `WEBKIT_*`) | Chưa đo khi chạy ứng dụng |
| Commit Git của PiBrowse | Chưa đo |
| Chế độ build (`Release` / cờ build) | Chưa build |

## Bảng kết quả đo dự kiến (tất cả để trống)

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

*(Chưa có bản ghi nào — sẽ cập nhật từ Giai đoạn 6–7 sau khi có số đo thực tế.)*
