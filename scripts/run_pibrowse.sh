#!/usr/bin/env bash
set -euo pipefail

# Script khởi chạy PiBrowse chuẩn cho Raspberry Pi Zero 2 W (X11/Openbox)
# Áp dụng TP-04: ép Cairo renderer và tắt DMA-BUF của WebKit để tránh treo CPU 96.6%
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BIN_PATH="$PROJECT_DIR/build/pibrowse"

if [ ! -x "$BIN_PATH" ]; then
  echo "[LỖI] Không tìm thấy file thực thi: $BIN_PATH" >&2
  echo "Hãy build trước bằng: cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j1" >&2
  exit 1
fi

export GSK_RENDERER="${GSK_RENDERER:-cairo}"
export WEBKIT_DISABLE_DMABUF_RENDERER="${WEBKIT_DISABLE_DMABUF_RENDERER:-1}"
export GTK_A11Y="${GTK_A11Y:-none}"

exec "$BIN_PATH" "$@"
