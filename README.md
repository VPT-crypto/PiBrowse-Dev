# PiBrowse

**PiBrowse** là trình duyệt web nhẹ, hiện đại và đa năng được phát triển bằng **C++**, **GTK4**, **WebKitGTK 6.0**, **CMake** và **GTK CSS**, hướng tới hoạt động ổn định trên **Raspberry Pi Zero 2 W (RAM 512 MB)**.

> **Trạng thái hiện tại:** Đang ở **Giai đoạn 1 — Kiểm tra môi trường Raspberry Pi và thư viện**. Workspace, tài liệu, cấu trúc Git local và script kiểm tra môi trường đã được khởi tạo; **chưa viết mã nguồn ứng dụng** cho đến khi hoàn tất kiểm chứng thực tế trên thiết bị mục tiêu.

## Môi trường mục tiêu

- Thiết bị: Raspberry Pi Zero 2 W
- RAM vật lý: 512 MB
- Hệ điều hành: Raspberry Pi OS Trixie (Debian 13)
- Kiến trúc: ARM 32-bit `armhf`
- CPU: BCM2710A1 (ARM Cortex-A53)

## Công nghệ bắt buộc

- C++ (C++17)
- GTK4 thuần (không sử dụng `libadwaita`)
- WebKitGTK 6.0 (nếu tương thích thực tế trên Raspberry Pi OS Trixie `armhf`; nếu không tương thích sẽ dừng và báo cáo trước khi đề xuất thay đổi)
- CMake + `pkg-config`
- GTK CSS

Không sử dụng: Electron, Chromium, QtWebEngine, engine Chromium nhúng, engine trình duyệt tự viết. Không đổi sang ARM64 hay thay hệ điều hành. Không tắt JavaScript để giảm RAM.

## Thứ tự ưu tiên

1. Chạy ổn định
2. Tiết kiệm RAM
3. Tiết kiệm CPU
4. Tương thích website
5. Hỗ trợ JavaScript
6. Giao diện hiện đại

## Tính năng PiBrowse V1 (mục tiêu)

- Hiển thị website với JavaScript được bật
- Thanh địa chỉ nhập URL, tự nhận diện URL hoặc từ khóa tìm kiếm
- Điều hướng: Back, Forward, Reload/Stop
- Mở tab mới, đóng tab, chuyển tab
- Trang tab mới hoàn toàn trắng (không tin tức, quảng cáo, hình nền)
- Hiển thị trạng thái tải trang (thanh tiến độ mảnh)
- Xử lý lỗi tải website và sự cố WebProcess an toàn

## Phong cách giao diện

Kết hợp phong cách Chrome và macOS tối giản, hạn chế animation và shadow:

- Thanh tab phía trên màu tối, tab bo góc trên, tab đang chọn sáng hơn
- Nút `+` mở tab mới, nút `×` đóng tab
- Ba nút cửa sổ đỏ, vàng, xanh
- Thanh địa chỉ bo tròn cùng cụm Back, Forward, Reload
- Khu vực website nền trắng

## Cấu trúc dự án

Hiện tại (Giai đoạn 1):

```text
PiBrowse/
├── README.md
├── ARCHITECTURE.md
├── CHANGELOG.md
├── ROADMAP.md
├── BENCHMARKS.md
├── .gitignore
├── .gitattributes
├── docs/
│   ├── KNOWN_ISSUES.md
│   └── TECHNICAL_PROPOSALS.md
└── scripts/
    └── check_env.sh
```

Cấu trúc mã nguồn dự kiến (sẽ tạo ở Giai đoạn 2–5):

```text
PiBrowse/
├── CMakeLists.txt
├── assets/
│   └── style.css
└── src/
    ├── main.cpp
    ├── browser_window.hpp / .cpp
    ├── tab_manager.hpp / .cpp
    ├── web_view.hpp / .cpp
    └── url_utils.hpp / .cpp
```

## Cách chạy kiểm tra môi trường trên Raspberry Pi Zero 2 W

Script [`scripts/check_env.sh`](scripts/check_env.sh) **chỉ đọc**, không cài đặt gói, không dùng `sudo` và không thay đổi bất kỳ cấu hình hệ thống nào.

```bash
chmod +x scripts/check_env.sh
./scripts/check_env.sh
```

Ghi lại toàn bộ kết quả xuất ra (hoặc lưu vào tệp `env-report-pi.txt` — đã được `.gitignore` bỏ qua):

```bash
./scripts/check_env.sh > env-report-pi.txt 2>&1
cat env-report-pi.txt
```

## Cấu trúc nhánh Git

- `main`: Phiên bản ổn định (không merge/push khi chưa được cho phép)
- `develop`: Nhánh tích hợp phát triển
- `feature/gtk4-ui`: Giao diện GTK4 và CSS
- `feature/webkit-engine`: Tích hợp WebKitGTK 6.0 và điều hướng
- `feature/performance`: Phân tích và tối ưu RAM/CPU
- `feature/testing`: Kiểm thử và đo đạc trên thiết bị thực tế
- `docs`: Cập nhật tài liệu dự án

## Tài liệu liên quan

- [ARCHITECTURE.md](ARCHITECTURE.md) — Kiến trúc kỹ thuật V1 đã thống nhất
- [ROADMAP.md](ROADMAP.md) — Lộ trình 7 giai đoạn
- [BENCHMARKS.md](BENCHMARKS.md) — Biểu mẫu đo RAM/CPU thực tế (chưa có số đo)
- [CHANGELOG.md](CHANGELOG.md) — Nhật ký thay đổi
- [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md) — Vấn đề và rủi ro đã biết
- [docs/TECHNICAL_PROPOSALS.md](docs/TECHNICAL_PROPOSALS.md) — Đề xuất tối ưu chờ kiểm chứng
