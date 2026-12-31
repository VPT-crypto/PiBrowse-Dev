# Các vấn đề và rủi ro đã biết (KNOWN_ISSUES)

Danh sách này ghi nhận các điểm chưa kiểm chứng, rủi ro tương thích và giới hạn hiện tại của **PiBrowse V1** (tổng hợp sau vòng phản biện giữa `main`, `engineer` và `critic`).

## 1. Đã xác nhận gói `armhf` trên Trixie — còn thiếu 3 gói `-dev`/build và smoke test runtime
- **Mức độ:** Trung bình (chờ xin phép cài và kiểm chứng runtime trước khi hoàn tất Giai đoạn 2–3)
- **Mô tả:** Đã xác nhận trực tiếp trên Raspberry Pi Zero 2 W (`Raspbian GNU/Linux 13 trixie`, `13.6`, `armhf`): gói runtime `libgtk-4-1` (`4.18.6+ds-2`) và `libwebkitgtk-6.0-4` (`2.48.0-1+rpi1`) **đã được cài sẵn**, cùng `build-essential 12.12`, `g++ 14.2.0`, `ninja-build 1.12.1`, `pkg-config 1.8.1`, `git 2.47.3`. Chỉ còn thiếu 3 gói: `cmake` (`3.31.6-2+rpi1`), `libgtk-4-dev` (`4.18.6+ds-2`), `libwebkitgtk-6.0-dev` (`2.48.0-1+rpi1`).
- **Lưu ý foreign arch:** Hệ thống có bật `Foreign architectures: arm64` — khi cài đặt phải kiểm tra `apt` chỉ cài gói `:armhf`, không kéo nhầm `:arm64`.
- **Hướng xử lý:** Chờ người dùng cho phép cài 3 gói trên, sau đó chạy smoke test runtime thật trên `Xorg :0`.

## 2. RAM khả dụng thực tế rất thấp (`425 MiB` total / `194 MiB` available)
- **Mức độ:** Cao
- **Mô tả:** Thực tế trên Pi Zero 2 W sau khi GPU/firmware giữ phần bộ nhớ và nền X11/Openbox chạy, `free -m` chỉ còn **`194 MiB` available** trên **`425 MiB` total** (`zram0` `850 MiB` nén `zstd` hiện mới dùng `536K`). Chưa có số liệu PSS/RSS/CPU đo thực tế của PiBrowse trên máy.
- **Hướng xử lý:** Tuyệt đối không chỉnh sửa zram; giữ UI cực nhẹ, lazy-init tab mới trắng, và đo đạc thực tế vào `BENCHMARKS.md` ngay từ smoke test và Giai đoạn 6–7.

## 3. GTK 4.18 loại bỏ legacy GL renderer — `VC4 V3D 2.1` chỉ có OpenGL 2.1 / GLES 2.0
- **Mức độ:** Cao
- **Mô tả:** Môi trường thực tế chạy **X11 + Openbox** (`Xorg :0`), không phải Wayland/`labwc`. GPU `Broadcom VC4 V3D 2.1` (Mesa `26.2.2`) chỉ hỗ trợ **OpenGL `2.1` (GLSL `1.20`)** và **OpenGL ES `2.0` (GLSL ES `1.0.16`)**. Trong khi đó **GTK 4.18 đã loại bỏ legacy GL renderer** (yêu cầu tối thiểu OpenGL `3.3` / OpenGL ES `3.0` / Vulkan để tăng tốc phần cứng). Do đó giao diện GTK4 nhiều khả năng phải fallback về **Cairo (CPU)**, đồng thời WebKitGTK `2.48.0` trên X11/VC4 có nguy cơ lỗi DMA-BUF/compositing.
- **Hướng xử lý:** Không hardcode `setenv()` trong mã nguồn V1. Khi smoke test trên `Xorg :0`, kiểm tra mặc định song song với `GSK_RENDERER=cairo`, `WEBKIT_DISABLE_DMABUF_RENDERER=1` và (nếu cần) `WEBKIT_DISABLE_COMPOSITING_MODE=1`. Giữ UI/CSS tối giản và không bo góc/đổ bóng cho cửa sổ cấp ngoài trên X11/Openbox.

## 4. Rủi ro kiến trúc 32-bit `armhf` (không gian địa chỉ, JavaScriptCore, `time64`)
- **Mức độ:** Trung bình–Cao
- **Mô tả:** WebKitGTK 6.0 và JavaScriptCore chủ yếu tối ưu cho 64-bit. Đã xác nhận Debian/Raspbian 13 Trixie `armhf` bật **`time64` (`t64`)** trong `CPPFLAGS` (`-D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64 -D_FORTIFY_SOURCE=2`).
- **Hướng xử lý:** Giữ nguyên cờ biên dịch mặc định của hệ thống/`pkg-config`, không tự ghi đè; kiểm thử runtime sớm ở Giai đoạn 3.

## 5. Sandbox WebKitGTK 6.0: đã có gói, cần xác nhận runtime `userns`
- **Mức độ:** Trung bình–Cao
- **Mô tả:** Đã xác nhận cài sẵn `bubblewrap 0.12.0` (`/usr/bin/bwrap`) và `xdg-dbus-proxy 0.1.6` (`/usr/bin/xdg-dbus-proxy`). Tuy nhiên `/proc/sys/kernel/unprivileged_userns_clone` không tồn tại trên nhân `6.18.50+rpt-rpi-v7` (nhân mới thường mặc định cho phép hoặc điều khiển theo cơ chế khác).
- **Hướng xử lý:** Bắt buộc kiểm chứng thực tế bằng PoC `WebKitWebView` tối thiểu xem sandbox có khởi chạy ổn định hay không.

## 6. Rủi ro hết bộ nhớ (OOM) khi biên dịch trực tiếp trên Pi (`194 MiB` available)
- **Mức độ:** Cao
- **Mô tả:** `ninja-build` mặc định chạy song song theo `nproc=4`; trên RAM khả dụng `194 MiB`, build song song, bật LTO hoặc dùng debug symbols đầy đủ (`-g`) rất dễ gây OOM hoặc treo máy.
- **Hướng xử lý:** Luôn truyền **`-j1`** tường minh (`cmake --build build -j1`), cấu hình `Release` (`-O2`), **không** bật LTO. (Đề xuất cross-compile dài hạn ghi trong `TECHNICAL_PROPOSALS.md`.)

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
