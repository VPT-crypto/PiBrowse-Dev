# Packaging PiBrowse as a `.deb`

Step-by-step instructions to build and install **PiBrowse 1.0.0** as a `.deb` package on **Raspberry Pi Zero 2 W** running **Raspberry Pi OS Trixie (`armhf`)**.

## 0. Prerequisites

- Run commands from the repository root (for example: `~/PiBrowse-Dev`).
- Required build packages: `cmake`, `ninja-build`, `g++`, `pkg-config`, `libgtk-4-dev`, `libwebkitgtk-6.0-dev`, `dpkg-dev`.
- Install if missing:
  ```bash
  sudo apt update
  sudo apt install -y cmake ninja-build g++ pkg-config libgtk-4-dev libwebkitgtk-6.0-dev
  ```

## 1. Build (Release, Single-Threaded)

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j1
```

> **Important:** Always use **`-j1`** on Pi Zero 2 W (`425 MiB` RAM) to avoid OOM crashes during compilation.

Verify the binary:
```bash
file build/pibrowse
ls -lh build/pibrowse
```

## 2. Stage Package Tree

Use CMake `install` with `DESTDIR` to copy the binary, `assets/style.css`, and `assets/pibrowse.desktop`:

```bash
rm -rf pkg
DESTDIR="$PWD/pkg" cmake --install build --prefix /usr
mkdir -p pkg/DEBIAN
```

Verify staged files:
```bash
find pkg -maxdepth 4 -type f | sort
```

Expected output:
```text
pkg/usr/bin/pibrowse
pkg/usr/share/applications/pibrowse.desktop
pkg/usr/share/pibrowse/style.css
```

## 3. Create `pkg/DEBIAN/control`

```bash
cat << 'EOF' > pkg/DEBIAN/control
Package: pibrowse
Version: 1.0.0
Section: web
Priority: optional
Architecture: armhf
Depends: libgtk-4-1, libwebkitgtk-6.0-4, bubblewrap, xdg-dbus-proxy
Recommends: gstreamer1.0-plugins-good, gstreamer1.0-plugins-bad, gstreamer1.0-libav
Maintainer: VPT-crypto
Description: Lightweight GTK4 + WebKitGTK 6.0 browser for Raspberry Pi Zero 2 W
EOF
```

`Recommends` enables common HTML5 audio/video codecs via GStreamer without hard-blocking installation.

Verify the desktop entry (already includes `GSK_RENDERER=cairo`, `WEBKIT_DISABLE_DMABUF_RENDERER=1`, `GTK_A11Y=none`, `MALLOC_ARENA_MAX=2`):
```bash
cat pkg/usr/share/applications/pibrowse.desktop
```

## 4. Build the `.deb`

```bash
dpkg-deb --root-owner-group --build pkg pibrowse_1.0.0_armhf.deb
ls -lh pibrowse_1.0.0_armhf.deb
```

## 5. Install & Verify

```bash
sudo dpkg -i pibrowse_1.0.0_armhf.deb
# Fix missing dependencies if any:
sudo apt --fix-broken install -y

which pibrowse
ls -l /usr/share/pibrowse/style.css /usr/share/applications/pibrowse.desktop
```

## 6. Run

- **Desktop menu:** *Network / Internet* -> **PiBrowse**.
- **From SSH:**
  ```bash
  DISPLAY=:0 GSK_RENDERER=cairo WEBKIT_DISABLE_DMABUF_RENDERER=1 GTK_A11Y=none MALLOC_ARENA_MAX=2 pibrowse "https://example.com"
  ```
  If `Failed to open display` occurs, add `XAUTHORITY=/home/vpt/.Xauthority`.

## 7. Uninstall

```bash
sudo apt remove pibrowse
# Remove package metadata too:
sudo apt purge pibrowse
```

## 8. Notes

- This package targets 32-bit **`armhf`** only; it will not install on `arm64` or `amd64`.
- After editing C++ code or `assets/style.css`, rerun steps 1 through 5 (and bump `Version` as needed).
- Documentation-only changes do not require rebuilding the `.deb`.
