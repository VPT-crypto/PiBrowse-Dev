# Các vấn đề và rủi ro đã biết (KNOWN_ISSUES)

Danh sách này ghi nhận các điểm chưa kiểm chứng, rủi ro tương thích và giới hạn hiện tại của **PiBrowse V1** (tổng hợp sau vòng phản biện giữa `main`, `engineer` và `critic`).

## 1. Chưa kiểm chứng thực tế trên Raspberry Pi OS Trixie `armhf`
- **Mức độ:** Cao (chặn chuyển sang Giai đoạn 2)
- **Mô tả:** Mới tra cứu thấy `libgtk-4-dev` (4.18.x) và `libwebkitgtk-6.0-dev` có mặt trong kho gói Debian 13 Trixie `armhf`, nhưng **chưa** kiểm chứng `apt-cache policy` trực tiếp trên Raspberry Pi OS Trixie `armhf` của Pi Zero 2 W.
- **Hướng xử lý:** Chạy `scripts/check_env.sh` trên Pi Zero 2 W thật. Nếu `webkitgtk-6.0` không khả dụng hoặc không tương thích thì **dừng và báo cáo** trước khi đề xuất thay đổi.

## 2. Chưa có số đo RAM / CPU / RSS thực tế
- **Mức độ:** Cao
- **Mô tả:** Mọi phân tích bộ nhớ hiện tại mới dừng ở mức định tính (đa tiến trình WebKit, overhead widget). Chưa có số liệu PSS/RSS/CPU đo thực tế trên RAM 512 MB.
- **Hướng xử lý:** Cập nhật `BENCHMARKS.md` sau khi hoàn thành Giai đoạn 6–7 trên thiết bị thật.

## 3. Rủi ro `GSK_RENDERER`, DMA-BUF và EGL trên VideoCore IV + Wayland
- **Mức độ:** Trung bình–Cao
- **Mô tả:** GPU VideoCore IV trên Pi Zero 2 W chỉ hỗ trợ OpenGL ES 2.0 và không có hỗ trợ Vulkan desktop hoàn chỉnh. Kết hợp với Wayland (`labwc`/compositor) có thể gặp lỗi màn hình trắng, nhấp nháy, hoặc hiệu năng kém với `GSK_RENDERER` hoặc DMA-BUF của WebKitGTK 6.0.
- **Hướng xử lý:** Không hardcode biến môi trường trong mã nguồn V1. Thu thập thông tin `/dev/dri/*`, Mesa, compositor qua `scripts/check_env.sh` và kiểm thử thực tế trước khi cân nhắc phương án fallback.

## 4. Rủi ro kiến trúc 32-bit `armhf` (không gian địa chỉ, JavaScriptCore, `time64`)
- **Mức độ:** Trung bình–Cao
- **Mô tả:** WebKitGTK 6.0 và JavaScriptCore chủ yếu được tối ưu cho nền tảng 64-bit; khi chạy trên ARM 32-bit `armhf` Cortex-A53 có thể xuất hiện lỗi runtime, giới hạn không gian địa chỉ hoặc hiệu năng khác thường. Ngoài ra, Debian 13 Trixie `armhf` áp dụng chuyển đổi `time64` (`t64`).
- **Hướng xử lý:** Giữ nguyên cờ biên dịch mặc định của hệ thống/`pkg-config` (`dpkg-buildflags`), kiểm chứng cả gói runtime (`libgtk-4-1`, `libwebkitgtk-6.0-4`) lẫn `-dev`, và kiểm thử sớm ở Giai đoạn 3.

## 5. Phụ thuộc bắt buộc của sandbox WebKitGTK 6.0
- **Mức độ:** Cao
- **Mô tả:** WebKitGTK 6.0 bắt buộc bật sandbox cho web process và phụ thuộc `bubblewrap` (`bwrap`), `xdg-dbus-proxy` cùng hỗ trợ user namespaces trong kernel. Nếu thiếu hoặc bị hạn chế trên Raspberry Pi OS Trixie, `WebKitWebView` có thể không khởi chạy được hoặc crash ngay.
- **Hướng xử lý:** `scripts/check_env.sh` đã bổ sung kiểm tra chỉ đọc cho `bwrap`, `xdg-dbus-proxy` và `/proc/sys/kernel/unprivileged_userns_clone`.

## 6. Rủi ro hết bộ nhớ (OOM) khi biên dịch trực tiếp trên Pi 512 MB
- **Mức độ:** Trung bình
- **Mô tả:** Biên dịch C++ song song (`-j4`), bật LTO hoặc tạo debug symbols đầy đủ (`-g`) có thể gây OOM hoặc treo máy trên RAM 512 MB.
- **Hướng xử lý:** Chốt hướng dẫn build mặc định trên Pi là `-j1`, cấu hình `Release` (`-O2`), không bật LTO. (Đề xuất cross-compile dài hạn ghi trong `TECHNICAL_PROPOSALS.md`.)

## 7. Rủi ro I/O chậm và hao mòn thẻ microSD từ disk cache
- **Mức độ:** Trung bình
- **Mô tả:** Persistent data và disk cache của WebKit ghi liên tục lên thẻ microSD có thể gây khựng giao diện (I/O stall) trên Pi Zero 2 W và giảm tuổi thọ thẻ nhớ.
- **Hướng xử lý:** Đánh giá thực tế ở Giai đoạn 6–7 và cân nhắc các phương án giới hạn cache / ephemeral trong `TECHNICAL_PROPOSALS.md`.

## 8. Môi trường phát triển hiện tại (Windows) thiếu toolchain Linux
- **Mức độ:** Thông tin
- **Mô tả:** Máy điều phối hiện chạy Windows và chỉ có `git` (`2.56.1.2`); không có `cmake`, `g++`, `clang++`, `pkg-config`, `ninja` hay thư viện GTK4/WebKitGTK 6.0.
- **Hướng xử lý:** Có thể soạn thảo tài liệu, thiết kế, và kiểm thử đơn vị phần `url_utils` thuần C++ trên host (khi có compiler); biên dịch và kiểm thử tích hợp GTK4/WebKitGTK phải thực hiện trên Raspberry Pi Zero 2 W (hoặc môi trường `armhf` phù hợp).

## 9. Giới hạn phạm vi tính năng PiBrowse V1
- **Mức độ:** Thấp (theo thiết kế)
- **Mô tả:** V1 chưa bao gồm quản lý tải xuống (download), dấu trang (bookmarks), lịch sử duyệt web (history), đồng bộ tài khoản, extension hay chặn quảng cáo. Phản hồi dạng download sẽ được bỏ qua an toàn qua `webkit_policy_decision_ignore()` để tránh treo.
- **Hướng xử lý:** Xem lộ trình mở rộng V2+ trong `docs/TECHNICAL_PROPOSALS.md`.
