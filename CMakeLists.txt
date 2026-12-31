cmake_minimum_required(VERSION 3.20)

project(PiBrowse
    VERSION 0.1.0
    DESCRIPTION "Trình duyệt web nhẹ, đa năng cho Raspberry Pi Zero 2 W"
    LANGUAGES CXX
)

# Chuẩn C++17, không dùng phần mở rộng đặc thù trình biên dịch
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Không ghi đè CMAKE_CXX_FLAGS/CPPFLAGS để bảo toàn các cờ hệ thống (bao gồm t64 trên armhf)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)
pkg_check_modules(WEBKIT6 REQUIRED IMPORTED_TARGET webkitgtk-6.0)

add_executable(pibrowse
    src/main.cpp
)

target_link_libraries(pibrowse PRIVATE
    PkgConfig::GTK4
    PkgConfig::WEBKIT6
)

# Bật cảnh báo biên dịch cơ bản để sớm phát hiện lỗi
target_compile_options(pibrowse PRIVATE
    -Wall
    -Wextra
)
