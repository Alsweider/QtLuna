#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
set -euo pipefail

src="$PWD"
qtroot="$RUNNER_TEMP/SDK"
mkdir -p "$qtroot" dist
archive() {
    curl -fsSL --retry 3 --max-time 150 "$1" -o "$RUNNER_TEMP/qt.7z"
    echo "$2  $RUNNER_TEMP/qt.7z" | shasum -a 256 -c -
    if command -v 7zz >/dev/null; then
        7zz x -y "-o$qtroot" "$RUNNER_TEMP/qt.7z"
    else
        7z x -y "-o$qtroot" "$RUNNER_TEMP/qt.7z"
    fi
}

if [[ "$RUNNER_OS" == Linux ]]; then
    archive 'https://download.qt.io/online/qtsdkrepository/linux_x64/desktop/qt6_653/qt.qt6.653.gcc_64/6.5.3-0-202309260341qtbase-Linux-RHEL_8_4-GCC-Linux-RHEL_8_4-X86_64.7z' f4b466016ddd643aa42018247d2a3d1d15b4574f3146735d8be821f5c183a6e6
    archive 'https://download.qt.io/online/qtsdkrepository/linux_x64/desktop/qt6_653/qt.qt6.653.gcc_64/6.5.3-0-202309260341icu-linux-Rhel7.2-x64.7z' 3b2efeeb3d94d3f65cb80bbcddc1a1f1468d310c06d5f810f0d6f833d5731bf4
    qt="$qtroot/6.5.3/gcc_64"
    export LD_LIBRARY_PATH="$qt/lib"
    target=Ubuntu-24.04-x64
    rpath='$ORIGIN/lib'
    test "$(uname -m)" = x86_64
else
    archive 'https://download.qt.io/online/qtsdkrepository/mac_x64/desktop/qt6_653/qt.qt6.653.clang_64/6.5.3-0-202309260341qtbase-MacOS-MacOS_12-Clang-MacOS-MacOS_12-X86_64-ARM64.7z' d861a82acfc2015e7fb48c20087a1066e7af31932dd99ba272169b3ae4c8b386
    qt="$qtroot/6.5.3/macos"
    arch=$(uname -m)
    case "$arch" in
        arm64) mac="an Apple Silicon Mac" ;;
        x86_64) mac="an Intel Mac" ;;
        *) echo "Unsupported Mac architecture: $arch" >&2; exit 1 ;;
    esac
    target="macOS-15-$arch"
    rpath='@executable_path/../Frameworks'
fi
printf '[Paths]\nPrefix=..\n' > "$qt/bin/qt.conf"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$qt" \
    -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON -DCMAKE_INSTALL_RPATH="$rpath" \
    -DCMAKE_MACOSX_BUNDLE=OFF
cmake --build build --parallel 3 --target LunaWidgetExplorer
version=$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' build/CMakeCache.txt)
base="LunaWidgetExplorer-$version-$target"
out="$src/$base"
mkdir -p "$out"
cp -R packaging/explorer/licenses "$out/"
cp LICENSE packaging/explorer/Qt-NOTICE.txt "$out/"
exe=build/example/LunaWidgetExplorer
if [[ ! -x "$exe" || -d "$exe" ]]; then
    exe=build/example/LunaWidgetExplorer.app/Contents/MacOS/LunaWidgetExplorer
fi

if [[ "$RUNNER_OS" == Linux ]]; then
    cp "$exe" "$out/LunaWidgetExplorer"
    cp packaging/explorer/ICU-license.html "$out/licenses/"
    mkdir -p "$out"/{lib,styles,plugins/platforms}
    cp build/plugins/styles/libluna.so "$out/styles/"
    cp "$qt/plugins/platforms/libqxcb.so" "$out/plugins/platforms/"
    for lib in Qt6Core Qt6Gui Qt6Widgets Qt6DBus Qt6XcbQpa Qt6OpenGL; do
        cp -L "$qt/lib/lib$lib.so.6" "$out/lib/"
    done
    for lib in icudata icuuc icui18n; do
        cp -L "$qt/lib/lib$lib.so.56" "$out/lib/"
    done
    printf '[Paths]\nPrefix=.\nPlugins=plugins\n' > "$out/qt.conf"
    printf 'Extract the whole folder and run ./LunaWidgetExplorer on Ubuntu 24.04 x64.\nUse Ctrl+F to find a widget. The app uses X11 or XWayland.\n' > "$out/START.txt"
    pkg="dist/$base.tar.gz"
    tar -czf "$pkg" "$base"
else
    app="$out/LunaWidgetExplorer.app"
    contents="$app/Contents"
    mkdir -p "$contents"/{Frameworks,MacOS/styles,Resources,PlugIns/platforms}
    cp "$exe" "$contents/MacOS/LunaWidgetExplorer"
    cp build/plugins/styles/libluna.* "$contents/MacOS/styles/"
    cp "$qt"/plugins/platforms/libq{cocoa,offscreen}.dylib "$contents/PlugIns/platforms/"
    # Copy only the runtime parts of the frameworks, without SDK headers.
    for lib in QtCore QtGui QtWidgets QtDBus; do
        framework="$contents/Frameworks/$lib.framework"
        original="$qt/lib/$lib.framework/Versions/A"
        mkdir -p "$framework/Versions/A"
        cp "$original/$lib" "$framework/Versions/A/"
        cp -R "$original/Resources" "$framework/Versions/A/"
        ln -s A "$framework/Versions/Current"
        ln -s Versions/Current/Resources "$framework/Resources"
        ln -s "Versions/Current/$lib" "$framework/$lib"
        codesign --force --sign - "$framework"
    done
    printf '[Paths]\nPlugins=PlugIns\n' > "$contents/Resources/qt.conf"
    cat > "$contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>LunaWidgetExplorer</string>
<key>CFBundleName</key><string>Luna Widget Explorer</string>
<key>CFBundleIdentifier</key><string>io.github.alsweider.LunaWidgetExplorer</string>
<key>CFBundleShortVersionString</key><string>$version</string>
<key>CFBundleVersion</key><string>$version</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
EOF
    for lib in "$contents"/{MacOS/styles,PlugIns/platforms}/*; do
        otool -L "$lib"
        codesign --force --sign - "$lib"
    done
    codesign --force --sign - "$app"
    printf 'Open LunaWidgetExplorer.app on %s. Press Command+F to find a widget.\nThis app is not notarized by Apple.\n' "$mac" > "$out/START.txt"
    pkg="dist/$base.zip"
    zip -q -r -y "$pkg" "$base"
fi

# Test the files users will receive, out of tree, with the original SDK offline.
unset LD_LIBRARY_PATH DYLD_LIBRARY_PATH QTDIR QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH
mv "$qtroot" "$RUNNER_TEMP/unused-sdk"
testdir="$RUNNER_TEMP/Portable check"
mkdir -p "$testdir"
if [[ "$RUNNER_OS" == Linux ]]; then
    tar -xzf "$pkg" -C "$testdir"
    cd "$testdir/$base"
    ldd ./LunaWidgetExplorer
    ldd plugins/platforms/libqxcb.so | tee "$RUNNER_TEMP/xcb-deps.log"
    if grep 'not found' "$RUNNER_TEMP/xcb-deps.log"; then exit 1; fi
    ldd ./LunaWidgetExplorer | grep 'Qt6Core' | grep -F "$testdir/"
    QT_DEBUG_PLUGINS=1 xvfb-run -a ./LunaWidgetExplorer --check > "$RUNNER_TEMP/test.log" 2>&1 || {
        tail -80 "$RUNNER_TEMP/test.log"
        exit 1
    }
else
    unzip -q "$pkg" -d "$testdir"
    cd "$testdir/$base"
    codesign --verify --deep --strict LunaWidgetExplorer.app
    lipo LunaWidgetExplorer.app/Contents/MacOS/LunaWidgetExplorer -verify_arch "$arch"
    lipo LunaWidgetExplorer.app/Contents/MacOS/styles/libluna.* -verify_arch "$arch"
    DYLD_PRINT_LIBRARIES=1 QT_QPA_PLATFORM=offscreen QT_DEBUG_PLUGINS=1 \
        ./LunaWidgetExplorer.app/Contents/MacOS/LunaWidgetExplorer --check > "$RUNNER_TEMP/test.log" 2>&1 || {
        tail -80 "$RUNNER_TEMP/test.log"
        exit 1
    }
    grep 'Frameworks/QtCore.framework/' "$RUNNER_TEMP/test.log" | grep 'LunaWidgetExplorer.app'
    QT_QPA_PLATFORM=cocoa QT_DEBUG_PLUGINS=1 \
        ./LunaWidgetExplorer.app/Contents/MacOS/LunaWidgetExplorer --check > "$RUNNER_TEMP/cocoa.log" 2>&1 || {
        tail -80 "$RUNNER_TEMP/cocoa.log"
        exit 1
    }
    grep -E 'libqcocoa.*loaded library|Checked "Dialogs' "$RUNNER_TEMP/cocoa.log"
    test "$(grep -c 'Checked "' "$RUNNER_TEMP/cocoa.log")" -eq 14
fi
grep -E 'Checked "|libluna\.' "$RUNNER_TEMP/test.log"
test "$(grep -c 'Checked "' "$RUNNER_TEMP/test.log")" -eq 14
cd "$src"
shasum -a 256 "$pkg"
