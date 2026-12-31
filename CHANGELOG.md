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

### Chưa thực hiện
- Chưa viết mã nguồn ứng dụng C++/GTK4/WebKitGTK 6.0 hay `CMakeLists.txt`.
- Chưa cài đặt thư viện hệ thống hoặc thay đổi cấu hình Raspberry Pi.
- Chưa có dữ liệu kiểm chứng thực tế từ Raspberry Pi Zero 2 W.
- Chưa push lên GitHub.
