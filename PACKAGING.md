# Packaging PiBrowse as a `.deb`

This guide explains, step by step, how to build PiBrowse into a `.deb` package on a Raspberry Pi Zero 2 W running Raspberry Pi OS Trixie (`armhf`).

## 0. Prerequisites

- You are in the root source directory, for example: ~/PiBrowse-stage4
- Required packages are installed: cmake, ninja-build, g++, libgtk-4-dev, libwebkitgtk-6.0-dev, dpkg-dev
- If not, install them:
  sudo apt update
  sudo apt install -y cmake ninja-build g++ pkg-config libgtk-4-dev libwebkitgtk-6.0-dev

## 1. Build the binary first

PiBrowse is a C++ program, so it must be compiled into an executable before packaging.

Run:
  cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
  cmake --build build -j1

Quick explanation:
- -B build: creates the build directory for compiled files.
- -DCMAKE_BUILD_TYPE=Release: optimized build without debug symbols.
- -j1: mandatory single-thread build on Pi Zero 2 W because it only has 425 MiB RAM; parallel builds can easily cause OOM and hang the system.

After building, the executable is at:
  build/pibrowse

Verify:
  file build/pibrowse
  ls -lh build/pibrowse

## 2. Create the package tree

A `.deb` package uses a directory tree that mirrors where files will be installed. The `pkg/` directory is the package root.

Run:
  mkdir -p pkg/DEBIAN \
           pkg/usr/bin \
           pkg/usr/share/pibrowse \
           pkg/usr/share/applications

Explanation:
- pkg/DEBIAN: holds the control file (package metadata, dependencies, version, etc.)
- pkg/usr/bin: where the pibrowse executable goes
- pkg/usr/share/pibrowse: where bundled resources such as style.css go
- pkg/usr/share/applications: where the .desktop entry goes (for the app menu icon)

## 3. Copy the binary and resources

Run:
  cp build/pibrowse pkg/usr/bin/
  cp assets/style.css pkg/usr/share/pibrowse/

Explanation:
- The binary will be installed to /usr/bin/pibrowse.
- style.css will be installed to /usr/share/pibrowse/style.css.

## 4. Create the control file

The control file contains package metadata: name, version, architecture, dependencies, maintainer.

Run:
  printf 'Package: pibrowse
Version: 0.1.0
Section: web
Priority: optional
Architecture: armhf
Depends: libgtk-4-1, libwebkitgtk-6.0-4, bubblewrap, xdg-dbus-proxy
Maintainer: VPT-crypto
Description: Lightweight GTK4 WebKitGTK 6.0 browser for Raspberry Pi Zero 2 W
' > pkg/DEBIAN/control

Field-by-field explanation:
- Package: pibrowse — package name.
- Version: 0.1.0 — package version.
- Section: web — application section.
- Priority: optional — priority level.
- Architecture: armhf — 32-bit architecture for Pi Zero 2 W.
- Depends: required packages; if missing, installation will fail until installed.
- Maintainer: maintainer name.
- Description: short description.

## 5. Create the `.desktop` entry

The `.desktop` file makes PiBrowse appear in the application menu and sets the required environment variables when launched.

Run:
  printf '[Desktop Entry]
Name=PiBrowse
Comment=Lightweight browser for Pi Zero 2 W
Exec=env GSK_RENDERER=cairo WEBKIT_DISABLE_DMABUF_RENDERER=1 pibrowse %%u
Icon=web-browser
Terminal=false
Type=Application
Categories=Network;WebBrowser;
' > pkg/usr/share/applications/pibrowse.desktop

Explanation:
- Name: display name in the menu.
- Comment: short description.
- Exec: command run when clicking the icon. It forces GSK_RENDERER=cairo and WEBKIT_DISABLE_DMABUF_RENDERER=1 to match the measured optimization on Pi Zero 2 W.
- %%u: printf converts %% to %, so the final file contains %u — the correct field for receiving a URL argument.
- Icon: system icon name.
- Terminal=false: do not open a terminal window.
- Type=Application: application entry.
- Categories: Network and WebBrowser.

After creating the file, verify that %u is correct:
  cat pkg/usr/share/applications/pibrowse.desktop

## 6. Build the `.deb`

Run:
  dpkg-deb --build pkg pibrowse_0.1.0_armhf.deb

Output:
  pibrowse_0.1.0_armhf.deb (about 8 KB)

To silence the owner/group warning:
  dpkg-deb --root-owner-group --build pkg pibrowse_0.1.0_armhf.deb

The warning "unusual owner or group 1000:1000" is harmless; --root-owner-group makes the package cleaner.

## 7. Install the package

Run:
  sudo dpkg -i pibrowse_0.1.0_armhf.deb

If dependencies are missing:
  sudo apt --fix-broken install -y

After installation, verify:
  which pibrowse
  ls -l /usr/share/applications/pibrowse.desktop

## 8. Run PiBrowse

Option 1: Launch from the desktop application menu.
Look for PiBrowse under Network/Internet and click it. The `.desktop` entry already sets the optimized environment variables.

Option 2: Run from SSH (must set DISPLAY):
  DISPLAY=:0 GSK_RENDERER=cairo WEBKIT_DISABLE_DMABUF_RENDERER=1 pibrowse "https://example.com"

If you still get "Failed to open display", also set XAUTHORITY:
  DISPLAY=:0 XAUTHORITY=/home/vpt/.Xauthority \
  GSK_RENDERER=cairo WEBKIT_DISABLE_DMABUF_RENDERER=1 pibrowse "https://example.com"

## 9. Uninstall

Run:
  sudo apt remove pibrowse

To remove configuration as well:
  sudo apt purge pibrowse

## 10. Notes when changing code

After modifying C++ code or style.css:
1. Rebuild:
   cmake --build build -j1
2. Copy files again:
   cp build/pibrowse pkg/usr/bin/
   cp assets/style.css pkg/usr/share/pibrowse/
3. Rebuild the package:
   dpkg-deb --root-owner-group --build pkg pibrowse_0.1.0_armhf.deb
4. Reinstall:
   sudo dpkg -i pibrowse_0.1.0_armhf.deb

## 11. Reference package tree (for verification only)

After completing the steps, the `pkg/` directory should contain something similar to the following structure. This is a reference example for checking that files are placed correctly; the exact layout may vary if you add extra resources later.

Example:

pkg/
├── DEBIAN/
│   └── control
└── usr/
    ├── bin/
    │   └── pibrowse
    └── share/
        ├── pibrowse/
        │   └── style.css
        └── applications/
            └── pibrowse.desktop

You can quickly verify the package tree with:
  find pkg -maxdepth 4 -type f | sort

Do not treat the example as a strict requirement: only the `DEBIAN/control` file and the files referenced by your `.desktop` entry and application runtime are required.

## 12. Notes

- This `.deb` is for armhf (Pi Zero 2 W 32-bit) only; it will not install on amd64 or arm64.
- No need to rebuild the package if you only change documentation (.md) or unrelated scripts.
- To change the package version, update Version in the control file and the `.deb` filename accordingly.
