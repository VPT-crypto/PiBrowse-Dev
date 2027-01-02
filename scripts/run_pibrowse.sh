#!/usr/bin/env bash
set -euo pipefail

# Optimized launcher for PiBrowse on Raspberry Pi Zero 2 W (X11/Openbox, 425 MiB RAM).
# Flags:
#   --no-compositing   Sets WEBKIT_DISABLE_COMPOSITING_MODE=1 (for A/B testing)
#   --allow-dmabuf     Leaves DMA-BUF renderer enabled (for A/B testing)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

if [ -x "$PROJECT_DIR/build/pibrowse" ]; then
  BIN_PATH="$PROJECT_DIR/build/pibrowse"
elif command -v pibrowse >/dev/null 2>&1; then
  BIN_PATH="$(command -v pibrowse)"
else
  echo "[ERROR] pibrowse executable not found." >&2
  echo "Build first: cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j1" >&2
  exit 1
fi

DISABLE_DMABUF=1
EXTRA_ARGS=()
for arg in "$@"; do
  case "$arg" in
    --no-compositing)
      export WEBKIT_DISABLE_COMPOSITING_MODE=1
      ;;
    --allow-dmabuf)
      DISABLE_DMABUF=0
      ;;
    *)
      EXTRA_ARGS+=("$arg")
      ;;
  esac
done

export GSK_RENDERER="${GSK_RENDERER:-cairo}"
if [ "$DISABLE_DMABUF" = "1" ]; then
  export WEBKIT_DISABLE_DMABUF_RENDERER="${WEBKIT_DISABLE_DMABUF_RENDERER:-1}"
fi
export GTK_A11Y="${GTK_A11Y:-none}"
# Limit glibc malloc arenas on 32-bit armhf to reduce memory fragmentation across threads
export MALLOC_ARENA_MAX="${MALLOC_ARENA_MAX:-2}"

exec "$BIN_PATH" "${EXTRA_ARGS[@]}"
