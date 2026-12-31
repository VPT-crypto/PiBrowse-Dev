#!/usr/bin/env bash
# Script kiểm tra môi trường Raspberry Pi Zero 2 W cho dự án PiBrowse (Giai đoạn 1)
# CHỈ ĐỌC: KHÔNG dùng sudo, KHÔNG cài đặt gói, KHÔNG thay đổi cấu hình hệ thống.

set -u

sep() {
    printf '\n==================== %s ====================\n' "$1"
}

run_if_exists() {
    local cmd="$1"
    shift
    if command -v "$cmd" >/dev/null 2>&1; then
        "$cmd" "$@" 2>&1 || printf '[CẢNH BÁO] Lệnh %s trả về mã lỗi %d\n' "$cmd" "$?"
    else
        printf '[THIẾU] Không tìm thấy lệnh: %s\n' "$cmd"
    fi
}

printf 'BÁO CÁO KIỂM TRA MÔI TRƯỜNG PIBROWSE (CHỈ ĐỌC)\n'
printf 'Thời gian chạy: %s\n' "$(date -Is 2>/dev/null || date)"

# 1. Hệ điều hành, phần cứng và kiến trúc (armhf / time64)
sep "1. HỆ ĐIỀU HÀNH & KIẾN TRÚC"
if [ -r /proc/device-tree/model ]; then
    printf 'Model bo mạch: %s\n' "$(tr -d '\0' < /proc/device-tree/model)"
else
    printf 'Model bo mạch: (không đọc được /proc/device-tree/model)\n'
fi

if [ -r /etc/os-release ]; then
    cat /etc/os-release
else
    printf '[CẢNH BÁO] Không tìm thấy /etc/os-release\n'
fi

printf '\n--- uname -a ---\n'
run_if_exists uname -a
printf '\n--- Kiến trúc & số nhân CPU ---\n'
run_if_exists dpkg --print-architecture
printf 'Foreign architectures: '
run_if_exists dpkg --print-foreign-architectures
printf 'getconf LONG_BIT: '
run_if_exists getconf LONG_BIT
printf 'nproc: '
run_if_exists nproc

printf '\n--- Cờ biên dịch mặc định (kiểm tra time64 / t64) ---\n'
if command -v dpkg-buildflags >/dev/null 2>&1; then
    printf 'CFLAGS: %s\n' "$(dpkg-buildflags --get CFLAGS 2>&1)"
    printf 'CXXFLAGS: %s\n' "$(dpkg-buildflags --get CXXFLAGS 2>&1)"
    printf 'CPPFLAGS: %s\n' "$(dpkg-buildflags --get CPPFLAGS 2>&1)"
else
    printf '[THIẾU] Không tìm thấy dpkg-buildflags (nằm trong gói dpkg-dev)\n'
fi

# 2. Bộ nhớ, swap, zram và dung lượng đĩa (chỉ đọc)
sep "2. RAM, SWAP, ZRAM & ĐĨA"
printf -- '--- free -m ---\n'
run_if_exists free -m
printf '\n--- swapon --show ---\n'
run_if_exists swapon --show
printf '\n--- /proc/swaps ---\n'
if [ -r /proc/swaps ]; then
    cat /proc/swaps
else
    printf '(không đọc được /proc/swaps)\n'
fi
printf '\n--- zram (chỉ đọc /sys/block/zram*) ---\n'
if compgen -G '/sys/block/zram*' >/dev/null 2>&1; then
    for z in /sys/block/zram*; do
        printf '%s: disksize=%s comp_algorithm=%s\n' \
            "$(basename "$z")" \
            "$(cat "$z/disksize" 2>/dev/null || printf 'N/A')" \
            "$(cat "$z/comp_algorithm" 2>/dev/null || printf 'N/A')"
    done
else
    printf '(không phát hiện thiết bị zram)\n'
fi
printf '\n--- df -h ---\n'
run_if_exists df -h

# 3. Yêu cầu sandbox bắt buộc của WebKitGTK 6.0
sep "3. SANDBOX WEBKITGTK 6.0"
printf 'bwrap: '
if command -v bwrap >/dev/null 2>&1; then
    command -v bwrap
    bwrap --version 2>&1 || true
else
    printf '[THIẾU] Chưa có bubblewrap (bwrap) - BẮT BUỘC cho WebKitGTK 6.0\n'
fi

printf 'xdg-dbus-proxy: '
if command -v xdg-dbus-proxy >/dev/null 2>&1; then
    command -v xdg-dbus-proxy
    xdg-dbus-proxy --version 2>&1 || true
else
    printf '[THIẾU] Chưa có xdg-dbus-proxy - BẮT BUỘC cho WebKitGTK 6.0\n'
fi

printf 'unprivileged_userns_clone: '
if [ -r /proc/sys/kernel/unprivileged_userns_clone ]; then
    cat /proc/sys/kernel/unprivileged_userns_clone
else
    printf '(không tồn tại file - nhân Linux có thể mặc định cho phép hoặc tắt qua cấu hình khác)\n'
fi

# 4. Phiên hiển thị, compositor và GPU
sep "4. HIỂN THỊ, COMPOSITOR & ĐỒ HỌA"
printf 'XDG_SESSION_TYPE=%s\n' "${XDG_SESSION_TYPE:-<trống>}"
printf 'XDG_CURRENT_DESKTOP=%s\n' "${XDG_CURRENT_DESKTOP:-<trống>}"
printf 'WAYLAND_DISPLAY=%s\n' "${WAYLAND_DISPLAY:-<trống>}"
printf 'DISPLAY=%s\n' "${DISPLAY:-<trống>}"
printf 'GDK_BACKEND=%s\n' "${GDK_BACKEND:-<trống>}"
printf 'GSK_RENDERER=%s\n' "${GSK_RENDERER:-<trống>}"
printf 'LANG=%s\n' "${LANG:-<trống>}"

printf '\n--- Biến môi trường WEBKIT_* ---\n'
if env | grep '^WEBKIT_' >/dev/null 2>&1; then
    env | grep '^WEBKIT_' | sort
else
    printf '(không có biến WEBKIT_* đang đặt)\n'
fi

printf '\n--- Thiết bị đồ họa /dev/dri ---\n'
if [ -d /dev/dri ]; then
    ls -l /dev/dri 2>&1
else
    printf '[CẢNH BÁO] Không tìm thấy /dev/dri\n'
fi

printf '\n--- Tiến trình compositor đang chạy (nếu có) ---\n'
if command -v pgrep >/dev/null 2>&1; then
    pgrep -a 'labwc|wayfire|sway|openbox|Xorg|Xwayland' 2>/dev/null || printf '(không phát hiện compositor trong danh sách kiểm tra)\n'
else
    printf '(không có lệnh pgrep)\n'
fi

printf '\n--- Công cụ chẩn đoán đồ họa (chỉ chạy nếu có sẵn) ---\n'
if command -v eglinfo >/dev/null 2>&1; then
    eglinfo -B 2>&1 | head -n 40 || true
else
    printf '(không có eglinfo)\n'
fi
if command -v glxinfo >/dev/null 2>&1; then
    glxinfo -B 2>&1 | head -n 40 || true
else
    printf '(không có glxinfo)\n'
fi
if command -v wlr-randr >/dev/null 2>&1; then
    wlr-randr 2>&1 | head -n 30 || true
else
    printf '(không có wlr-randr)\n'
fi

# 5. Gói hệ thống (dev & runtime) và công cụ biên dịch
sep "5. GÓI GTK4 / WEBKITGTK 6.0 / TOOLCHAIN"
PACKAGES=(
    build-essential
    g++
    cmake
    ninja-build
    pkg-config
    git
    libgtk-4-1
    libgtk-4-dev
    libwebkitgtk-6.0-4
    libwebkitgtk-6.0-dev
    bubblewrap
    xdg-dbus-proxy
    libgl1-mesa-dri
    mesa-vulkan-drivers
    labwc
    wayfire
    xdg-desktop-portal
    xdg-desktop-portal-wlr
    xdg-desktop-portal-gtk
)

printf -- '--- Trạng thái đã cài (dpkg-query) ---\n'
if command -v dpkg-query >/dev/null 2>&1; then
    for pkg in "${PACKAGES[@]}"; do
        status="$(dpkg-query -W -f='${Status} | ${Version} | ${Architecture}' "$pkg" 2>/dev/null || true)"
        if [ -n "$status" ]; then
            printf '  %-24s : %s\n' "$pkg" "$status"
        else
            printf '  %-24s : CHƯA CÀI\n' "$pkg"
        fi
    done
else
    printf '[THIẾU] Không tìm thấy dpkg-query\n'
fi

printf '\n--- Khả dụng trong kho apt (apt-cache policy) ---\n'
if command -v apt-cache >/dev/null 2>&1; then
    apt-cache policy \
        libgtk-4-1 libgtk-4-dev \
        libwebkitgtk-6.0-4 libwebkitgtk-6.0-dev \
        cmake ninja-build g++ pkg-config \
        bubblewrap xdg-dbus-proxy 2>&1
else
    printf '[THIẾU] Không tìm thấy apt-cache\n'
fi

printf '\n--- Phiên bản công cụ build ---\n'
run_if_exists g++ --version | head -n 1
run_if_exists cmake --version | head -n 1
run_if_exists ninja --version
run_if_exists pkg-config --version
run_if_exists git --version

printf '\n--- Kiểm tra pkg-config cho gtk4 & webkitgtk-6.0 ---\n'
if command -v pkg-config >/dev/null 2>&1; then
    for mod in gtk4 webkitgtk-6.0; do
        if pkg-config --exists "$mod" 2>/dev/null; then
            printf '[OK] %s phiên bản: %s\n' "$mod" "$(pkg-config --modversion "$mod" 2>&1)"
            printf '     cflags: %s\n' "$(pkg-config --cflags "$mod" 2>&1)"
            printf '     libs  : %s\n' "$(pkg-config --libs "$mod" 2>&1)"
        else
            printf '[CHƯA CÓ] pkg-config chưa tìm thấy mô-đun %s (thường do chưa cài gói -dev)\n' "$mod"
        fi
    done
else
    printf '[THIẾU] Không thể kiểm tra vì thiếu pkg-config\n'
fi

sep "KẾT THÚC KIỂM TRA"
printf 'Hoàn tất kiểm tra chỉ đọc. Không có thay đổi nào được thực hiện trên hệ thống.\n'
