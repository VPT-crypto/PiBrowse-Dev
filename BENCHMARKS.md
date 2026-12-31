# Kết quả đo hiệu năng (BENCHMARKS)

> **Nguyên tắc bắt buộc:** Tuyệt đối **không** đưa số liệu giả định hoặc ước lượng chưa đo. Tất cả các chỉ số dưới đây phải được thu thập trực tiếp trên **Raspberry Pi Zero 2 W (512 MB RAM, Raspberry Pi OS Trixie `armhf`)**.

## Thông tin cấu hình đo (chưa điền — chờ thiết bị thực tế)

| Thông số | Giá trị thực tế |
| --- | --- |
| Ngày đo | Chưa đo |
| Thiết bị / Bo mạch | Chưa đo |
| Hệ điều hành / Phiên bản nhân (Kernel) | Chưa đo |
| Kiến trúc (`dpkg --print-architecture` / `LONG_BIT`) | Chưa đo |
| Tổng RAM vật lý / Swap / ZRAM | Chưa đo |
| Display server / Compositor | Chưa đo |
| Phiên bản GTK4 (`pkg-config --modversion gtk4`) | Chưa đo |
| Phiên bản WebKitGTK (`pkg-config --modversion webkitgtk-6.0`) | Chưa đo |
| Biến môi trường đồ họa (`GSK_RENDERER`, `WEBKIT_*`) | Chưa đo |
| Commit Git của PiBrowse | Chưa đo |
| Chế độ build (`Release` / cờ build) | Chưa đo |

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
