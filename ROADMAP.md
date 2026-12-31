# Lộ trình phát triển PiBrowse V1 (ROADMAP)

Dự án được phát triển tuần tự qua **7 giai đoạn**. Mỗi giai đoạn đều phải có kiểm tra thực tế và báo cáo kết quả bằng tiếng Việt trước khi chuyển sang giai đoạn tiếp theo.

| Giai đoạn | Tên giai đoạn | Trạng thái | Tiêu chí hoàn thành |
| --- | --- | --- | --- |
| 1 | Kiểm tra môi trường Raspberry Pi và thư viện | **Đang thực hiện** | Thu thập kết quả `scripts/check_env.sh` trên Pi Zero 2 W thật; xác nhận `armhf`, Trixie, RAM trống, sandbox (`bwrap`, `xdg-dbus-proxy`), khả năng cài `libgtk-4-dev` và `libwebkitgtk-6.0-dev`. Nếu `webkitgtk-6.0` không tương thích thì dừng và báo cáo. |
| 2 | Tạo cửa sổ GTK4 đầu tiên | Chưa bắt đầu | Tạo `CMakeLists.txt` tối thiểu và `src/main.cpp` mở cửa sổ GTK4 cơ bản; biên dịch sạch (`-j1`, `Release`) và chạy ổn định trên Pi. |
| 3 | Tích hợp WebKitGTK 6.0 | Chưa bắt đầu | Nhúng `WebKitWebView` với `WebKitNetworkSession`/`WebKitWebContext` dùng chung, bật JS, tải được một trang web mẫu; kiểm tra `web-process-terminated` và `load-failed`. |
| 4 | Dựng giao diện PiBrowse | Chưa bắt đầu | Áp dụng `assets/style.css` phong cách Chrome + macOS tối giản: thanh tab tối, 3 nút đỏ/vàng/xanh, tab bo góc, thanh địa chỉ bo tròn, Back/Forward/Reload, vùng web nền trắng, không animation dư thừa. |
| 5 | Hoàn thiện chức năng tab và điều hướng | Chưa bắt đầu | Hoàn tất `url_utils` (URL/tìm kiếm), mở/đóng/chuyển tab, lazy-init tab mới trắng, tiến độ tải mảnh, xử lý lỗi tải và crash web process, phím tắt cơ bản. |
| 6 | Kiểm thử trên Raspberry Pi Zero 2 W | Chưa bắt đầu | Kiểm thử độ ổn định thực tế với nhiều loại website (nhẹ, có JS vừa/nặng), mở/đóng tab lặp lại, kiểm tra sandbox, Wayland/X11, rò rỉ tham chiếu/bộ nhớ. |
| 7 | Đo RAM, CPU và tối ưu | Chưa bắt đầu | Đo thực tế và cập nhật `BENCHMARKS.md`; phân tích đề xuất trong `docs/TECHNICAL_PROPOSALS.md`; chỉ triển khai tối ưu sau khi được duyệt và đo lại trước/sau. |

## Nguyên tắc cổng kiểm duyệt

- Không bỏ qua Giai đoạn 1 (kiểm tra tương thích thực tế trên `armhf`).
- Hỏi ý kiến trước khi cài đặt/gỡ gói hệ thống, thay đổi cấu hình Pi, xóa dữ liệu, ghi đè mã nguồn hiện có, merge vào `main`, push GitHub hoặc thay đổi công nghệ lõi.
- Không triển khai các ý tưởng tối ưu chưa kiểm chứng khi chưa cập nhật vào `docs/TECHNICAL_PROPOSALS.md` và đo đạc thực tế.
