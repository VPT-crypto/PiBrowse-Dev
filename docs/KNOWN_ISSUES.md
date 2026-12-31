# Các vấn đề và rủi ro đã biết (KNOWN_ISSUES)

Danh sách này ghi nhận các điểm chưa kiểm chứng, rủi ro tương thích và giới hạn hiện tại của **PiBrowse V1** (tổng hợp sau vòng phản biện giữa `main`, `engineer` và `critic`).

## 1. Đã hoàn tất cài toolchain `armhf` và kiểm chứng runtime PoC WebKitGTK 6.0 (Giai đoạn 3)
- **Mức độ:** Thấp (chỉ còn xác nhận hiển thị trực quan và A/B `DISABLE_DMABUF` nếu cần)
- **Mô tả:** Đã cài và xác nhận trực tiếp trên Raspberry Pi Zero 2 W (`Raspbian GNU/Linux 13 trixie`, `13.6`, `armhf`): `cmake 3.31.6`, `gtk4 4.18.6`, `webkitgtk-6.0 2.48.0`. Đã biên dịch sạch PoC Giai đoạn 3 (`GNU 14.2.0`, `-j1`, `Release`, 0 lỗi/0 cảnh báo), tải thành công `selftest` (chạy JS trả `title: JS_OK`) và `https://example.com` (`title: Example Domain`).
- **Lưu ý foreign arch:** Toàn bộ gói đã cài đều là `:armhf` hoặc `:all`, không kéo nhầm `:arm64`.
- **Hướng xử lý:** Xác nhận hình ảnh hiển thị thực tế trên màn hình Pi (chưa bị trắng/đen) trước khi đóng hoàn toàn Giai đoạn 3 và chuyển sang Giai đoạn 4.

## 2. RAM khả dụng thực tế rất thấp (`425 MiB` total / `194–207 MiB` available; `zram0` đã dùng `82–92 MiB`)
- **Mức độ:** Cao
- **Mô tả:** Thực tế trên Pi Zero 2 W sau khi GPU/firmware giữ phần bộ nhớ và nền X11/Openbox chạy, `free -m` chỉ còn **`194 MiB` available** lúc idle trên **`425 MiB` total** (`zram0` `850 MiB` nén `zstd`). Khi chạy **1 tab** PoC WebKitGTK 6.0 ở Giai đoạn 3, tổng PSS 5 tiến trình đã là **`138,329 kB` (~135.1 MiB)** (`selftest`) đến **`159,242 kB` (~155.5 MiB)** (`https://example.com`), và `zram0` ghi nhận **`82–92 MiB` used** (lưu ý có thể bao gồm cả trang bộ nhớ nền bị đẩy ra sau quá trình biên dịch/chạy liên tiếp).
- **Hướng xử lý:** Tuyệt đối không chỉnh sửa zram; giữ UI cực nhẹ, lazy-init tab mới trắng, và kiểm soát chặt số lượng `WebKitWebProcess` thường trú ở Giai đoạn 4–7.

## 3. GTK 4.18 fallback sang `GskVulkanRenderer` (`libvulkan_lvp.so`) và hành vi GL/DMA-BUF của WebKitGTK 2.48
- **Mức độ:** Cao (**đã kiểm chứng thực tế Giai đoạn 2 & 3**)
- **Mô tả:** Trên **X11 + Openbox** (`Xorg :0`) với GPU `Broadcom VC4 V3D 2.1` (chỉ có OpenGL `2.1` / OpenGL ES `2.0`), GTK 4.18 báo `Not using GL: Unable to create a GL context` và **tự động fallback sang `GskVulkanRenderer` dùng `libvulkan_lvp.so` (Vulkan phần mềm / Lavapipe qua LLVM 19.1)**! Kết quả đo Giai đoạn 2: chế độ mặc định tốn **`99,924 kB` RSS / `89,524 kB` PSS / `22,248 kB` Private_Dirty** và **`25.2%` CPU** (4s đầu). Khi chạy với `GSK_RENDERER=cairo`, giảm xuống **`67,560 kB` RSS / `57,999 kB` PSS / `9,548 kB` Private_Dirty** (**-35.2% PSS**) và **`16.4%` CPU**. Sang Giai đoạn 3 (chạy kèm `WebKitWebView`), ở chế độ WebKit mặc định vẫn xuất hiện cảnh báo `Disabled hardware acceleration because GTK failed to initialize GL: Unable to create a GL context.` nhưng không crash; tiến trình `pibrowse` chỉ tốn **`51,968–55,186 kB` PSS**. Ở Test 2 (`WEBKIT_DISABLE_DMABUF_RENDERER=1`), cảnh báo đó không xuất hiện (tuy nhiên cần đo A/B cùng 1 URL để kết luận khác biệt tài nguyên).
- **Hướng xử lý:** Dùng cặp biến môi trường **`GSK_RENDERER=cairo WEBKIT_DISABLE_DMABUF_RENDERER=1`** qua script launcher (`TP-04`, không hardcode `setenv()`), vì phép đo A/B `https://example.com` cho thấy chế độ mặc định chưa tải xong sau 8s (`WebKitWebProcess` `96.6%` CPU, chưa ra `load-changed`). Giữ UI/CSS tối giản và không bo góc/đổ bóng cửa sổ cấp ngoài trên X11/Openbox.

## 4. Rủi ro kiến trúc 32-bit `armhf` (không gian địa chỉ, JavaScriptCore, `time64`)
- **Mức độ:** Trung bình–Cao
- **Mô tả:** WebKitGTK 6.0 và JavaScriptCore chủ yếu tối ưu cho 64-bit. Đã xác nhận Debian/Raspbian 13 Trixie `armhf` bật **`time64` (`t64`)** trong `CPPFLAGS` (`-D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64 -D_FORTIFY_SOURCE=2`).
- **Hướng xử lý:** Giữ nguyên cờ biên dịch mặc định của hệ thống/`pkg-config`, không tự ghi đè; kiểm thử runtime sớm ở Giai đoạn 3.

## 5. Sandbox WebKitGTK 6.0 (`bwrap` / `xdg-dbus-proxy`) — ĐÃ XÁC NHẬN HOẠT ĐỘNG
- **Mức độ:** Thông tin (**đã kiểm chứng thực tế Giai đoạn 3**)
- **Mô tả:** Dù `/proc/sys/kernel/unprivileged_userns_clone` không tồn tại trên nhân `6.18.50+rpt-rpi-v7`, kết quả Giai đoạn 3 cho thấy **2 tiến trình `bwrap`** khởi chạy sạch ở cả 2 kịch bản (`PSS = 120 + 142 kB` và `120 + 143 kB`), không có lỗi `userns` hay quyền truy cập. Cảnh báo duy nhất từ tiến trình sandbox (`process:2`) là `Can't connect to a11y bus: Could not connect: No such file or directory` (không ảnh hưởng chức năng, do bus trợ năng không chạy).
- **Hướng xử lý:** Giữ nguyên sandbox mặc định của WebKitGTK 6.0 (không tắt sandbox). Không cần cấu hình thêm nhân Linux.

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
