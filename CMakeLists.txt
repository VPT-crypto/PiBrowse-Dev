cmake_minimum_required(VERSION 3.20)
project(PiBrowse VERSION 1.0.0 DESCRIPTION "Lightweight GTK4 + WebKitGTK 6.0 web browser for Raspberry Pi Zero 2 W" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)
pkg_check_modules(WEBKIT6 REQUIRED IMPORTED_TARGET webkitgtk-6.0)

# Pure C++17 core library (URL normalization, search engines, settings, bookmarks, history)
add_library(pibrowse_core STATIC
    src/url_utils.cpp
    src/storage.cpp
)
target_include_directories(pibrowse_core PUBLIC src)
target_compile_options(pibrowse_core PRIVATE -Wall -Wextra)

add_executable(pibrowse
    src/main.cpp
    src/browser_window.cpp
    src/tab_manager.cpp
    src/web_view.cpp
)

target_link_libraries(pibrowse PRIVATE
    pibrowse_core
    PkgConfig::GTK4
    PkgConfig::WEBKIT6
)

target_compile_definitions(pibrowse PRIVATE
    PIBROWSER_STYLE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/style.css"
)

target_compile_options(pibrowse PRIVATE -Wall -Wextra)

include(GNUInstallDirs)
install(TARGETS pibrowse RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES assets/style.css DESTINATION ${CMAKE_INSTALL_DATADIR}/pibrowse)
install(FILES assets/pibrowse.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
