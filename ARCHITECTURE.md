# Kiến trúc kỹ thuật PiBrowse V1

Tài liệu này ghi lại phương án kiến trúc đã được thống nhất giữa nhóm phát triển (`main`, `engineer`, `critic`) trước khi bắt đầu viết mã nguồn ở Giai đoạn 2.

> **Lưu ý:** Toàn bộ chi tiết dưới đây là thiết kế mục tiêu cho **GTK4 + WebKitGTK 6.0**. Các API nhạy cảm phiên bản (phạm vi `WebKitMemoryPressureSettings`, `WebKitCacheModel`, tên property Back/Forward) phải được đối chiếu trực tiếp với header `webkitgtk-6.0` thực tế trên Raspberry Pi OS Trixie `armhf` ở Giai đoạn 1–3.

## 1. Nguyên tắc thiết kế

1. **Ưu tiên ổn định, RAM thấp, CPU thấp** trên Raspberry Pi Zero 2 W (512 MB RAM, Cortex-A53 `armhf`).
2. **Dùng GTK4 thuần**, không phụ thuộc `libadwaita` (`Adw`) để giảm dependency, giảm overhead khởi tạo/bộ nhớ và tránh xung đột theme khi áp dụng GTK CSS phong cách Chrome + macOS.
3. **Giữ JavaScript bật** (`enable-javascript = TRUE`). Không tắt JS để đánh đổi khả năng tương thích website.
4. **Không hardcode giả thuyết đồ họa/bộ nhớ**: chưa gọi `setenv()` cho `GSK_RENDERER`, `WEBKIT_DISABLE_DMABUF_RENDERER`, `WEBKIT_DISABLE_COMPOSITING_MODE` hay đặt ngưỡng cứng cho memory pressure trước khi có kết quả kiểm thử thực tế trên VideoCore IV.
5. **Tối thiểu hóa abstraction và hiệu ứng đồ họa** để giảm redraw loop và mức tiêu thụ CPU.

## 2. Phân tách module dự kiến

| Tệp / Module | Trách nhiệm | Phụ thuộc |
| --- | --- | --- |
| `src/main.cpp` | Khởi tạo `GtkApplication`, nạp `assets/style.css` (đường dẫn cài đặt từ CMake + fallback cạnh executable), khởi tạo dùng chung `WebKitNetworkSession`, `WebKitWebContext`, `WebKitSettings`, mở `BrowserWindow`. | GTK4, WebKitGTK 6.0 |
| `src/browser_window.{hpp,cpp}` | `GtkApplicationWindow` sử dụng CSD (`GtkHeaderBar`), thanh tab tối + nút `+`, thanh điều hướng (Back, Forward, Reload/Stop, thanh địa chỉ `GtkEntry` bo tròn, `GtkProgressBar` mảnh 2px), vùng nội dung `GtkStack`. | GTK4 |
| `src/tab_manager.{hpp,cpp}` | Quản lý vòng đời danh sách tab (mở, đóng, chuyển tab), lazy-init `WebKitWebView`, đồng bộ tiêu đề, URL, tiến độ tải và trạng thái nút điều hướng của tab đang hoạt động với `BrowserWindow`. | GTK4, `web_view`, `url_utils` |
| `src/web_view.{hpp,cpp}` | Lớp bọc mỏng quản lý vòng đời GObject của `WebKitWebView`, kết nối tín hiệu điều hướng/tải trang/lỗi/sự cố tiến trình, áp dụng `WebKitSettings`. | GTK4, WebKitGTK 6.0 |
| `src/url_utils.{hpp,cpp}` | Chuẩn hóa chuỗi nhập từ thanh địa chỉ: nhận diện scheme (`http://`, `https://`), tên miền/`localhost`/IP, hoặc chuyển thành URL tìm kiếm. | **Thuần C++17** (unit test được ngay trên Windows/host) |
| `assets/style.css` | CSS GTK4 tối giản phong cách Chrome + macOS. Tránh `animation`, `transition` và `box-shadow` nặng. | GTK CSS |

## 3. Quyết định thiết kế GTK4 & Giao diện

- **Cửa sổ & 3 nút đỏ/vàng/xanh (CSD trên X11 + Openbox):** Môi trường thực tế chạy **X11 + Openbox** (`Xorg :0`), không phải Wayland/`labwc`. Dùng `gtk_window_set_titlebar()` (`GtkHeaderBar` CSD) để bỏ khung server-side của Openbox, **không** bo góc hoặc đổ bóng ở `window` cấp ngoài (X11/Openbox thường không chạy alpha compositor nên dễ tạo góc vuông/viền đen). Chỉ bo góc tab, thanh địa chỉ và nút bên trong thanh tab nền đặc. Ưu tiên 3 `GtkButton` riêng (tắt `show-title-buttons`) để giữ màu macOS ổn định bất kể theme LXDE/Openbox; cần kiểm chứng `GtkWindowHandle` trên Openbox không nuốt sự kiện click nút và double-click phóng to.
- **Renderer đồ họa (GTK 4.18 trên `VC4 V3D 2.1`):** GTK 4.18 đã **loại bỏ legacy GL renderer**, nâng yêu cầu tăng tốc phần cứng lên OpenGL 3.3+ / OpenGL ES 3.0+ / Vulkan. Do Pi Zero 2 W chỉ có **OpenGL 2.1 / OpenGL ES 2.0**, GTK4 sẽ phải fallback về **Cairo (render bằng CPU)**. Vì vậy càng phải giữ UI/CSS tối giản tuyệt đối (không shadow, không blur, không animation). Chưa hardcode `GSK_RENDERER` trong code trước khi chạy smoke test thật.
- **Tab mới trắng (Lazy-Init):** Khi người dùng nhấn `+`, hiển thị trang trắng thuần GTK (`GtkBox` nền trắng) và **chưa khởi tạo `WebKitWebView`**. Nhờ vậy không phát sinh thêm `WebKitWebProcess` khi chỉ mở tab chờ; `WebKitWebView` chỉ được tạo khi người dùng nhập URL hoặc tìm kiếm.
- **Không animation không cần thiết:** `GtkStack` bắt buộc đặt `GTK_STACK_TRANSITION_TYPE_NONE`. Không dùng `GtkSpinner` quay liên tục trên các tab nền để tránh vòng lặp vẽ lại (redraw loop) gây tốn CPU; chỉ hiển thị `GtkProgressBar` mảnh 2px cho tab đang active.
- **Cuộn trang:** Không bọc `WebKitWebView` trong `GtkScrolledWindow` (trong GTK4, `WebKitWebView` tự quản lý cuộn).
- **Phím tắt:** Dùng `GtkShortcutController` (dự kiến: `Ctrl+T` mở tab, `Ctrl+W` đóng tab, `Ctrl+L` focus thanh địa chỉ, `Ctrl+R` tải lại, `Alt+Left`/`Alt+Right` Back/Forward).

## 4. Quyết định tích hợp WebKitGTK 6.0

- **Header:** Dùng `<gtk/gtk.h>` và `<webkit/webkit.h>` (thay cho `<webkit2/webkit2.h>` của bản 4.1).
- **Tài nguyên dùng chung:** Dùng chung 1 `WebKitNetworkSession` (persistent hoặc theo cấu hình đã đo) và 1 `WebKitWebContext` để chia sẻ cookie, cache và network process giữa các tab.
- **Khởi tạo `WebKitWebView`:** Sử dụng `g_object_new(WEBKIT_TYPE_WEB_VIEW, "network-session", session, "web-context", ctx, "settings", settings, nullptr)` vì WebKitGTK 6.0 không cung cấp hàm cũ `webkit_web_view_new_with_network_session`.
- **Cài đặt `WebKitSettings`:**
  - `enable-javascript = TRUE` (bắt buộc).
  - Tắt `enable-developer-extras = FALSE` ở bản Release.
- **Chính sách bộ nhớ & cache (cần kiểm chứng thực tế trên Pi):**
  - Rà soát phạm vi tác động của `webkit_network_session_set_memory_pressure_settings()` trên header thực tế trước khi cấu hình.
  - Ba mức `WebKitCacheModel` cần đối chiếu đo đạc: `DOCUMENT_VIEWER` (RAM thấp nhất, dễ phải tải lại tốn CPU), `DOCUMENT_BROWSER`, `WEB_BROWSER`. Chưa áp đặt mức nào trước khi có số đo.
- **Xử lý tín hiệu cốt lõi:**
  - `load-changed`: cập nhật nút Reload↔Stop, thanh tiến độ và thanh URL.
  - `notify::estimated-load-progress`: cập nhật `GtkProgressBar`.
  - `notify::title`, `notify::uri`: cập nhật tiêu đề tab và thanh địa chỉ.
  - `load-failed`: bỏ qua `WEBKIT_NETWORK_ERROR_CANCELLED`; các lỗi tải thông thường hiển thị trang lỗi gọn nhẹ qua `webkit_web_view_load_alternate_html()` và trả `TRUE`.
  - `decide-policy`: giữ `NAVIGATION_ACTION` trong tab hiện tại; mở `NEW_WINDOW_ACTION` thành tab mới thay vì cửa sổ popup ngoài; với `RESPONSE` không hỗ trợ (ví dụ file tải về ở V1), gọi `webkit_policy_decision_ignore()` để tránh treo/rò tài nguyên.
  - `web-process-terminated`: đặc biệt với `EXCEEDED_MEMORY_LIMIT` và `CRASHED`, **không** tự động reload và **không** gọi `load-alternate-html()` (vì sẽ khởi tạo ngay một WebProcess mới gây vòng lặp OOM). Thay vào đó, chuyển trang `GtkStack` của tab sang widget lỗi tĩnh thuần GTK có nút **Tải lại** thủ công và giải phóng `WebKitWebView` cũ.
- **Đóng tab an toàn:** Gỡ widget khỏi `GtkStack`, ngắt sạch signal handler và giải phóng toàn bộ tham chiếu GObject. Mặc định **không** gọi `webkit_web_view_terminate_web_process()` khi đóng tab để tránh vô tình kết thúc tiến trình dùng chung với tab khác (nếu có).

## 5. Lưu ý CMake & Biên dịch trên Raspberry Pi Zero 2 W

- Chuẩn C++17.
- Tìm thư viện qua `find_package(PkgConfig REQUIRED)` với `IMPORTED_TARGET` cho `gtk4` và `webkitgtk-6.0`.
- Tách `url_utils` thành thư viện tĩnh riêng để dễ kiểm thử đơn vị độc lập trên máy host/Windows.
- Giữ nguyên cờ biên dịch hệ thống / `pkg-config` để đảm bảo tương thích `time64` (`t64`) trên Debian 13 Trixie `armhf`.
- **Tránh OOM khi biên dịch trực tiếp trên Pi (`425 MiB` tổng / `194 MiB` khả dụng):**
  - Đã có sẵn `ninja-build 1.12.1`; lưu ý `ninja` mặc định chạy song song theo `nproc=4` rất dễ gây OOM. Bắt buộc dùng **`-j1`** tường minh:
    ```bash
    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j1
    ```
  - Ưu tiên cấu hình `Release` (`-O2`, không dùng debug symbols `-g` đầy đủ).
  - **Không** bật LTO (Link-Time Optimization).

## 6. Sơ đồ luồng tổng quan (V1)

```mermaid
flowchart TD
    App["GtkApplication (main.cpp)"] --> Shared["Tài nguyên dùng chung: WebKitNetworkSession + WebKitWebContext + WebKitSettings"]
    App --> Win["BrowserWindow (GtkApplicationWindow + GtkHeaderBar CSD)"]
    Win --> TabMgr["TabManager"]
    TabMgr --> Blank["Tab mới trắng: GtkBox thuần (chưa tạo WebProcess)"]
    TabMgr --> View["WebView wrapper (WebKitWebView lazy-init)"]
    TabMgr --> Url["url_utils (C++17 thuần)"]
    View --> Shared
    View --> Err["Lỗi tải: load-alternate-html / Crash hoặc OOM: widget lỗi GTK tĩnh"]
```
