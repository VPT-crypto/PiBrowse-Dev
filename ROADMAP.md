# Lộ trình phát triển PiBrowse V1 (ROADMAP)

Dự án được phát triển tuần tự qua **7 giai đoạn**. Mỗi giai đoạn đều phải có kiểm tra thực tế và báo cáo kết quả bằng tiếng Việt trước khi chuyển sang giai đoạn tiếp theo.

| Giai đoạn | Tên giai đoạn | Trạng thái | Tiêu chí hoàn thành |
| --- | --- | --- | --- |
| 1 | Kiểm tra môi trường Raspberry Pi và thư viện | **Hoàn tất** | Đã xác nhận `armhf`, Raspbian 13 Trixie, `X11 + Openbox`, `VC4 V3D 2.1`, `bwrap`/`xdg-dbus-proxy`, và cài xong `cmake 3.31.6`, `libgtk-4-dev 4.18.6`, `libwebkitgtk-6.0-dev 2.48.0` (100% `:armhf`/`:all`). |
| 2 | Tạo cửa sổ GTK4 đầu tiên | **Hoàn tất** | Đã biên dịch sạch (`-j1`, `Release`) và chạy trên `DISPLAY=:0`; phát hiện fallback `GskVulkanRenderer`/`libvulkan_lvp.so` (`89,524 kB` PSS) vs `GSK_RENDERER=cairo` (`57,999 kB` PSS, -35.2%). |
| 3 | Tích hợp WebKitGTK 6.0 | **Hoàn tất (kèm kiểm chứng trực quan ở GĐ4)** | Build sạch (`GNU 14.2.0`, `-j1`, `Release`), JS OK (`title: JS_OK`), `bwrap` OK. A/B `example.com`: `cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1` tải hoàn tất (`155.5 MiB` PSS); mặc định chưa xong sau 8s (`96.6%` CPU). |
| 4 | Dựng giao diện PiBrowse | **Sẵn sàng** | Áp dụng `assets/style.css` phong cách Chrome + macOS tối giản: thanh tab tối, 3 nút đỏ/vàng/xanh, tab bo góc, thanh địa chỉ bo tròn, Back/Forward/Reload, vùng web nền trắng, không animation dư thừa. |
| 5 | Hoàn thiện chức năng tab và điều hướng | Chưa bắt đầu | Hoàn tất `url_utils` (URL/tìm kiếm), mở/đóng/chuyển tab, lazy-init tab mới trắng, tiến độ tải mảnh, xử lý lỗi tải và crash web process, phím tắt cơ bản. |
| 6 | Kiểm thử trên Raspberry Pi Zero 2 W | Chưa bắt đầu | Kiểm thử độ ổn định thực tế với nhiều loại website (nhẹ, có JS vừa/nặng), mở/đóng tab lặp lại, kiểm tra sandbox, Wayland/X11, rò rỉ tham chiếu/bộ nhớ. |
| 7 | Đo RAM, CPU và tối ưu | Chưa bắt đầu | Đo thực tế và cập nhật `BENCHMARKS.md`; phân tích đề xuất trong `docs/TECHNICAL_PROPOSALS.md`; chỉ triển khai tối ưu sau khi được duyệt và đo lại trước/sau. |

## Nguyên tắc cổng kiểm duyệt

- Không bỏ qua Giai đoạn 1 (kiểm tra tương thích thực tế trên `armhf`).
- Hỏi ý kiến trước khi cài đặt/gỡ gói hệ thống, thay đổi cấu hình Pi, xóa dữ liệu, ghi đè mã nguồn hiện có, merge vào `main`, push GitHub hoặc thay đổi công nghệ lõi.
- Không triển khai các ý tưởng tối ưu chưa kiểm chứng khi chưa cập nhật vào `docs/TECHNICAL_PROPOSALS.md` và đo đạc thực tế.
