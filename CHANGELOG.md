# Nhật ký thay đổi (CHANGELOG)

Tất cả các thay đổi đáng chú ý của dự án **PiBrowse** được ghi nhận tại đây.

## [Chưa phát hành] — Giai đoạn 1 (Khởi tạo dự án)

### Đã thêm
- Khởi tạo workspace tại `C:\Users\trong.kk\.gemini\antigravity\scratch\PiBrowse`.
- Thiết lập kho Git cục bộ với các nhánh: `main`, `develop`, `feature/gtk4-ui`, `feature/webkit-engine`, `feature/performance`, `feature/testing`, `docs`.
- Thêm `.gitignore` và `.gitattributes` (đảm bảo định dạng dòng LF cho tệp `.sh` và tài liệu).
- Tạo bộ tài liệu tiếng Việt:
  - `README.md`
  - `ARCHITECTURE.md` (tổng hợp phương án đồng thuận sau phản biện giữa `main`, `engineer`, `critic`)
  - `ROADMAP.md`
  - `BENCHMARKS.md` (biểu mẫu ghi nhận số đo thực tế, chưa có số liệu)
  - `CHANGELOG.md`
  - `docs/KNOWN_ISSUES.md`
  - `docs/TECHNICAL_PROPOSALS.md`
- Tạo script kiểm tra môi trường chỉ đọc `scripts/check_env.sh` (hỗ trợ kiểm tra OS, `armhf`/`t64`, RAM/swap/zram, đĩa, sandbox `bwrap`/`xdg-dbus-proxy`, Wayland/X11/GPU, `apt-cache policy`, `dpkg-query` và `pkg-config`).

### Đã kiểm chứng thực tế trên Pi Zero 2 W (Giai đoạn 1)
- Nhận và phân tích kết quả `scripts/check_env.sh` từ `Raspberry Pi Zero 2 W Rev 1.0` (`Raspbian GNU/Linux 13 trixie`, `armhf`, kernel `6.18.50+rpt-rpi-v7`, `X11 + Openbox`, `VC4 V3D 2.1` OpenGL `2.1`/GLES `2.0`, `425 MiB` total / `194 MiB` available, `libgtk-4-1 4.18.6+ds-2`, `libwebkitgtk-6.0-4 2.48.0-1+rpi1`, `bubblewrap 0.12.0`, `xdg-dbus-proxy 0.1.6`).
- Sửa lỗi `printf: --: invalid option` ở 2 dòng trong `scripts/check_env.sh` bằng `printf --`.
- Cập nhật `README.md`, `ARCHITECTURE.md`, `BENCHMARKS.md`, `ROADMAP.md`, `docs/KNOWN_ISSUES.md` và `docs/TECHNICAL_PROPOSALS.md` theo dữ liệu thật (đặc biệt lưu ý GTK 4.18 bỏ legacy GL/GLES 2.0, X11 + Openbox CSD, build `ninja` bắt buộc `-j1`, foreign arch `arm64`).

### Đã kiểm chứng thực tế trên Pi Zero 2 W (Giai đoạn 2 & 3)
- **Giai đoạn 1 (cài toolchain):** Đã cài `cmake 3.31.6`, `libgtk-4-dev 4.18.6`, `libwebkitgtk-6.0-dev 2.48.0` (100% `:armhf`/`:all`, không kéo `arm64`; Mesa nâng từ `26.2.2` lên `26.2.8`).
- **Giai đoạn 2 (GTK4 thuần):** Phát hiện GTK 4.18 trên `X11 + Openbox` / `VC4 V3D 2.1` tự fallback sang `GskVulkanRenderer` (`libvulkan_lvp.so`, `89,524 kB` PSS) so với `GSK_RENDERER=cairo` (`57,999 kB` PSS, giảm `-35.2%` PSS và `-57.1%` `Private_Dirty`).
- **Giai đoạn 3 (PoC WebKitGTK 6.0):** Thêm `CMakeLists.txt` và `src/main.cpp` tối thiểu. Biên dịch sạch trên Pi (`GNU 14.2.0`, `-j1`, `Release`, 0 cảnh báo/0 lỗi). Kiểm chứng thành công:
  - Sandbox `bubblewrap` (`bwrap` 2 tiến trình, ~`262–263 kB` PSS) chạy ổn định, không có lỗi `userns`.
  - JavaScript hoạt động (`selftest` trả `title: JS_OK`).
  - HTTPS/TLS hoạt động (`https://example.com` trả `title: Example Domain`).
  - Tổng PSS 5 tiến trình: `138,329 kB` (~`135.1 MiB`) cho `selftest` và `159,242 kB` (~`155.5 MiB`) cho `example.com`; tiến trình UI `pibrowse` chỉ tốn `51,968–55,186 kB` PSS.

### Chưa thực hiện
- Chưa xác nhận trực quan bằng mắt thường nội dung hiển thị trên màn hình Pi ở Giai đoạn 3 (và phép đo A/B cùng 1 URL giữa WebKit mặc định vs `WEBKIT_DISABLE_DMABUF_RENDERER=1`).
- Chưa xây dựng giao diện Chrome + macOS (Giai đoạn 4) và đầy đủ tab/điều hướng (Giai đoạn 5).
- Chưa thay đổi cấu hình Raspberry Pi.
- Chưa push lên GitHub.
