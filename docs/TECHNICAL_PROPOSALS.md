# Đề xuất kỹ thuật và tối ưu (TECHNICAL_PROPOSALS)

> **Quy tắc:** Mọi ý tưởng tối ưu hoặc mở rộng mới phải được ghi tại đây và **chưa được tự ý triển khai** trước khi có số đo/kiểm chứng thực tế và được chấp thuận.

---

## TP-01: Ngủ đông / giải phóng tab nền (Tab Hibernation)

- **Vấn đề:** Trong WebKitGTK 6.0, mỗi tab đang mở website (và đặc biệt khi điều hướng khác domain với PSON) có thể giữ một `WebKitWebProcess` riêng, nhanh chóng vượt quá 512 MB RAM khi mở nhiều tab trên Pi Zero 2 W.
- **Giải pháp:** Lưu URL và tiêu đề của các tab nền không hoạt động lâu (hoặc khi vượt ngưỡng số tab đang nạp), giải phóng `WebKitWebView` của tab đó và thay bằng placeholder GTK nhẹ; khi người dùng chọn lại tab sẽ tạo lại view và tải lại URL.
- **Ưu điểm:** Giảm mạnh số lượng `WebKitWebProcess` thường trú, hạn chế nguy cơ OOM toàn hệ thống.
- **Nhược điểm:** Mất trạng thái DOM/form/cuộn trang tạm thời của tab bị giải phóng; tốn thời gian và CPU tải lại khi quay lại tab.
- **Ảnh hưởng đến RAM và CPU:** Kỳ vọng giảm đáng kể RAM khi mở nhiều tab; tăng nhẹ CPU/mạng khi người dùng chuyển lại tab đã giải phóng *(chưa có số đo thực tế)*.
- **Độ phức tạp:** Trung bình.
- **Rủi ro tương thích:** Trung bình (có thể mất dữ liệu người dùng đang nhập dở trên tab nền — cần cơ chế cảnh báo hoặc loại trừ tab phát âm thanh/có form).
- **Trạng thái:** Đề xuất — chưa triển khai.

---

## TP-02: Tinh chỉnh `WebKitMemoryPressureSettings`, `WebKitCacheModel` và `WebKitHardwareAccelerationPolicy`

- **Vấn đề:** Giá trị mặc định của WebKitGTK hướng tới máy tính để bàn nhiều GB RAM, có thể chưa phù hợp với 512 MB RAM và CPU Cortex-A53 trên Pi Zero 2 W.
- **Giải pháp:** Sau khi đối chiếu đúng chữ ký API trên header `webkitgtk-6.0` của Trixie và đo baseline ở Giai đoạn 6, thử nghiệm có kiểm soát:
  - `WebKitMemoryPressureSettings` (qua `webkit_network_session_set_memory_pressure_settings()` nếu đúng phạm vi).
  - Ba mức `WebKitCacheModel`: `WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER`, `DOCUMENT_BROWSER`, `WEB_BROWSER`.
  - `WebKitHardwareAccelerationPolicy`: `ON_DEMAND`, `ALWAYS`, `NEVER`.
- **Ưu điểm:** Tận dụng cơ chế quản lý tài nguyên gốc của WebKit, ít mã tùy biến.
- **Nhược điểm:** Đánh đổi giữa RAM, CPU và độ mượt (ví dụ `DOCUMENT_VIEWER` tiết kiệm RAM hơn nhưng tải lại nhiều tốn CPU Cortex-A53).
- **Ảnh hưởng đến RAM và CPU:** Tùy từng tham số; bắt buộc đo đối chiếu trước/sau trong `BENCHMARKS.md` *(chưa có số đo)*.
- **Độ phức tạp:** Thấp–Trung bình.
- **Rủi ro tương thích:** Thấp–Trung bình (cần kiểm chứng phạm vi tác động đối với web process vs network process).
- **Trạng thái:** Đề xuất — chờ dữ liệu đo thực tế.

---

## TP-03: Chế độ ephemeral / giới hạn kích thước disk cache

- **Vấn đề:** Ghi disk cache/storage liên tục lên thẻ microSD trên Pi Zero 2 W có thể gây khựng giao diện (I/O stall) và hao mòn thẻ nhớ.
- **Giải pháp:** Cho phép cấu hình chế độ `ephemeral` (tùy chọn) hoặc đặt giới hạn chặt hơn cho cache trên đĩa, tránh ghi dữ liệu không cần thiết.
- **Ưu điểm:** Giảm thao tác ghi lên thẻ microSD, khởi động gọn nhẹ hơn.
- **Nhược điểm:** Tải lại tài nguyên từ mạng thường xuyên hơn; ở chế độ ephemeral sẽ không giữ cookie/phiên đăng nhập sau khi đóng trình duyệt.
- **Ảnh hưởng đến RAM và CPU:** Chế độ ephemeral có thể giữ nhiều dữ liệu hơn trong RAM tạm thay vì đĩa; tăng tải mạng/CPU khi điều hướng lại *(chưa đo)*.
- **Độ phức tạp:** Thấp.
- **Rủi ro tương thích:** Trung bình (ảnh hưởng trải nghiệm đăng nhập/lưu phiên nếu dùng ephemeral làm mặc định).
- **Trạng thái:** Đề xuất — chưa triển khai.

---

## TP-04: Profile launcher cấu hình renderer / DMA-BUF cho VideoCore IV

- **Vấn đề:** Thực tế Giai đoạn 2 trên Pi Zero 2 W (`X11 + Openbox`, `Broadcom VC4 V3D 2.1`) cho thấy GTK 4.18 không tạo được GL context và tự fallback sang `GskVulkanRenderer` dùng **Vulkan phần mềm (`libvulkan_lvp.so` / Lavapipe + LLVM)** tốn **`89,524 kB` PSS** (so với `GSK_RENDERER=cairo` chỉ **`57,999 kB` PSS**, giảm **35.2% PSS** và **57.1% Private_Dirty**). Ngoài ra WebKitGTK `2.48.0` trên X11/VC4 vẫn có rủi ro DMA-BUF/compositing.
- **Giải pháp:** Giữ mã nguồn sạch (không hardcode `setenv()` vội); sau khi đo thêm cùng `WebKitWebView` ở Giai đoạn 3, tạo script khởi chạy/desktop entry dùng `GSK_RENDERER=cairo` (và `WEBKIT_DISABLE_DMABUF_RENDERER=1` hoặc `WEBKIT_DISABLE_COMPOSITING_MODE=1` nếu thực nghiệm cho thấy cần thiết).
- **Ưu điểm:** Giảm mạnh RAM và CPU ngay trên tầng UI (đã đo được -31.5 MB PSS ở Giai đoạn 2); dễ đối chiếu A/B khi chẩn đoán lỗi đồ họa trên thiết bị thật.
- **Nhược điểm:** Cairo vẽ hoàn toàn trên CPU nên cần kiểm chứng độ mượt khi cuộn trang/tương tác kết hợp `WebKitWebView`.
- **Ảnh hưởng đến RAM và CPU:**
  - Giai đoạn 2 (chỉ GTK4): `cairo` giảm **31,525 kB PSS** (`89,524` → `57,999 kB`), giảm **12,700 kB Private_Dirty**, CPU 4s đầu giảm từ `25.2%` → `16.4%`.
  - Giai đoạn 3 (kèm `WebKitWebView` + `cairo`): `pibrowse` giữ ở mức **`51,968–55,186 kB` PSS**; cảnh báo `Disabled hardware acceleration because GTK failed to initialize GL` xuất hiện ở chế độ WebKit mặc định và không xuất hiện khi bật `WEBKIT_DISABLE_DMABUF_RENDERER=1`. Chưa có phép đo A/B cùng một URL giữa hai chế độ WebKit.
- **Độ phức tạp:** Thấp.
- **Rủi ro tương thích:** Thấp (không thay đổi cấu hình hệ thống toàn cục).
- **Trạng thái:** **Chấp thuận cho profile launcher thử nghiệm** — kết quả A/B Giai đoạn 3 cho thấy `GSK_RENDERER=cairo` + `WEBKIT_DISABLE_DMABUF_RENDERER=1` tải xong `https://example.com`, còn WebKit mặc định chưa xong sau 8s (`WebKitWebProcess` `96.6%` CPU). Giữ dạng script launcher, không hardcode `setenv()` trong mã nguồn.

---

## TP-05: Thiết lập Cross-Compile `armhf` từ máy phát triển mạnh

- **Vấn đề:** Biên dịch C++ trực tiếp trên Pi Zero 2 W (512 MB RAM, Cortex-A53) với `-j1` chậm và có rủi ro OOM khi mã nguồn lớn dần.
- **Giải pháp:** Xây dựng quy trình cross-compile (sysroot Raspberry Pi OS Trixie `armhf` hoặc container `armhf`) trên máy phát triển mạnh hơn rồi chép binary sang Pi kiểm thử.
- **Ưu điểm:** Rút ngắn thời gian build đáng kể, loại bỏ nguy cơ OOM khi biên dịch trên Pi.
- **Nhược điểm:** Cài đặt và đồng bộ sysroot Debian 13 Trixie `armhf` (đặc biệt `t64`) phức tạp, dễ lệch phiên bản thư viện runtime so với Pi thật.
- **Ảnh hưởng đến RAM và CPU:** Không ảnh hưởng đến runtime PiBrowse; giải phóng RAM/CPU của Pi trong quá trình phát triển.
- **Độ phức tạp:** Cao.
- **Rủi ro tương thích:** Trung bình (lệch ABI/phiên bản gói nếu sysroot không khớp hoàn toàn).
- **Trạng thái:** Đề xuất — chưa triển khai.

---

## TP-06: Chặn tracker/quảng cáo nhẹ bằng `WebKitUserContentFilterStore`

- **Vấn đề:** Các website hiện đại thường nạp nhiều script quảng cáo và tracker nặng, làm tăng mạnh RAM và CPU dù trình duyệt vẫn phải giữ JavaScript bật.
- **Giải pháp:** Tích hợp bộ quy tắc gọn nhẹ qua API gốc `WebKitUserContentFilterStore` của WebKitGTK (biên dịch sẵn từ danh sách quy tắc chọn lọc, giữ JS hoạt động bình thường cho nội dung chính).
- **Ưu điểm:** Giảm lượng request/script thừa ở tầng engine mà không tắt JavaScript; hiệu năng tốt hơn lọc bằng JS extension.
- **Nhược điểm:** Cần bảo trì danh sách quy tắc; bước biên dịch filter lần đầu tốn RAM/CPU tạm thời trên Pi.
- **Ảnh hưởng đến RAM và CPU:** Có tiềm năng giảm RAM/CPU khi duyệt web có nhiều quảng cáo, nhưng tăng chi phí khởi tạo bộ lọc *(chưa đo)*.
- **Độ phức tạp:** Trung bình.
- **Rủi ro tương thích:** Trung bình (có thể chặn nhầm tài nguyên cần thiết trên một số website nếu quy tắc quá chặt).
- **Trạng thái:** Đề xuất — chưa triển khai (sau V1).

---

## TP-07: Hỗ trợ tải xuống (download), dấu trang (bookmarks) và lịch sử (history) tối giản

- **Vấn đề:** V1 bỏ qua tải xuống và chưa có bookmarks/history để giữ phạm vi gọn và ổn định.
- **Giải pháp:** Ở V2+, bổ sung xử lý `WebKitDownload` cơ bản cùng tệp dữ liệu cục bộ nhẹ (ví dụ JSON/plain text hoặc SQLite tối giản) không tạo daemon chạy nền.
- **Ưu điểm:** Nâng cao tính đa năng cho sử dụng hằng ngày.
- **Nhược điểm:** Tăng mã nguồn cần bảo trì, thêm thao tác ghi tệp trên thẻ microSD và tăng diện tích bề mặt lỗi bảo mật/UI.
- **Ảnh hưởng đến RAM và CPU:** Không đáng kể nếu chỉ nạp theo yêu cầu và không giữ lịch sử lớn trong bộ nhớ *(chưa đo)*.
- **Độ phức tạp:** Trung bình.
- **Rủi ro tương thích:** Thấp.
- **Trạng thái:** Đề xuất — chưa triển khai (dành cho V2+).
