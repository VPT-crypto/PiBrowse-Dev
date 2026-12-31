cmake_minimum_required(VERSION 3.20)
project(PiBrowse VERSION 0.2.0 DESCRIPTION "Trình duyệt web nhẹ, đa năng cho Raspberry Pi Zero 2 W" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)
pkg_check_modules(WEBKIT6 REQUIRED IMPORTED_TARGET webkitgtk-6.0)

add_executable(pibrowse
    src/main.cpp
    src/browser_window.cpp
)

target_link_libraries(pibrowse PRIVATE
    PkgConfig::GTK4
    PkgConfig::WEBKIT6
)

target_compile_definitions(pibrowse PRIVATE
    PIBROWSER_STYLE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/style.css"
)

target_compile_options(pibrowse PRIVATE -Wall -Wextra)
