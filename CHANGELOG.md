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

### Chưa thực hiện
- Chưa cài 3 gói còn thiếu (`cmake`, `libgtk-4-dev`, `libwebkitgtk-6.0-dev`) — đang chờ sự cho phép của người dùng.
- Chưa chạy smoke test runtime cho sandbox `bwrap`, renderer GTK4/WebKitGTK trên `Xorg :0`.
- Chưa viết mã nguồn ứng dụng C++/GTK4/WebKitGTK 6.0 hay `CMakeLists.txt`.
- Chưa thay đổi cấu hình Raspberry Pi.
- Chưa push lên GitHub.
