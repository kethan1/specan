#!/usr/bin/env bash
# Usage: packaging/build.sh DEPENDENCIES [PROGRAM]
#
# Builds and tests the project in the current directory with the libraries in DEPENDENCIES/prefix
# and Qt in DEPENDENCIES/qt. For a PROGRAM, leaves something in `dist` that runs without them.

set -euo pipefail

dependencies=$(cd "$1" && pwd)
program=${2:-}
prefix=$dependencies/prefix
system=$(uname)
# The first one with everything that std::format needs.
export MACOSX_DEPLOYMENT_TARGET=13.3

options=(-DCMAKE_BUILD_TYPE=Release)
case $system in
Linux)
    qt=$(echo "$dependencies"/qt/*/gcc_64)
    options+=(-DCMAKE_INSTALL_PREFIX=/usr)
    ;;
Darwin)
    qt=$(echo "$dependencies"/qt/*/macos)
    # macdeployqt looks for Qt in this path before it removes it.
    options+=(-DCMAKE_INSTALL_BINDIR=. -DCMAKE_INSTALL_RPATH="$qt/lib")
    ;;
MINGW*)
    qt=
    prefix=$(cygpath -m "$prefix")
    # Where libbladeRF puts its DLL.
    export PATH="$dependencies/prefix/lib:$PATH"
    options+=(-DCMAKE_INSTALL_BINDIR=.)
    ;;
esac

# starts COMMAND... succeeds if a program is still running after a few seconds.
starts() {
    "$@" &
    local pid=$!
    sleep 8
    if ! kill "$pid"; then
        echo "$1 did not keep running" >&2
        return 1
    fi
    wait "$pid" || true
}

package_for_linux() {
    local tools=$dependencies/linuxdeploy
    local releases=https://github.com/linuxdeploy
    mkdir -p "$tools"
    (
        cd "$tools"
        curl -fsSL --retry 3 \
            -O $releases/linuxdeploy/releases/download/1-alpha-20250213-2/linuxdeploy-x86_64.AppImage \
            -O $releases/linuxdeploy-plugin-qt/releases/download/1-alpha-20250213-1/linuxdeploy-plugin-qt-x86_64.AppImage
        sha256sum -- *
        chmod +x -- *
    )

    DESTDIR=$PWD/build/AppDir cmake --install build --strip
    # Tools for the command line only need the C and C++ runtime.
    find build/AppDir/usr/bin -type f ! -name "$program" -exec mv -t dist {} +
    # Qt needs libOpenGL, which many distributions only install on demand. Everything in it is also in
    # libGL, so an empty library that refers to the one of the system can take its place.
    gcc -shared -o build/libOpenGL.so.0 -Wl,-soname,libOpenGL.so.0 -Wl,--no-as-needed -lGL
    APPIMAGE_EXTRACT_AND_RUN=1 PATH="$tools:$PATH" QMAKE="$qt/bin/qmake" \
        LD_LIBRARY_PATH="$prefix/lib:$qt/lib" LDAI_OUTPUT="dist/$program-x86_64.AppImage" \
        linuxdeploy-x86_64.AppImage --appdir build/AppDir --plugin qt --output appimage \
        --library build/libOpenGL.so.0
}

package_for_macos() {
    local volume=build/volume
    cmake --install build --strip --prefix $volume
    "$qt/bin/macdeployqt" "$volume/$program.app" -codesign=-
    codesign --verify --deep --strict "$volume/$program.app"
    starts "$volume/$program.app/Contents/MacOS/$program" --simulate
    hdiutil create -volname "$program" -srcfolder $volume -format UDZO \
        "dist/$program-$(uname -m).dmg"
}

package_for_windows() {
    cmake --install build --strip --prefix dist
    windeployqt6 --no-translations --no-compiler-runtime "dist/$program.exe"
    # Copies what the programs and the plugins of Qt load from MSYS2.
    find dist \( -name '*.exe' -o -name '*.dll' \) -exec ldd {} + | awk '{print $3}' | sort -u |
        grep -iE "^($MINGW_PREFIX|$(cygpath -u "$prefix"))/" | xargs cp -n -t dist
    starts env "PATH=$(cygpath -S):$(cygpath -W)" "dist/$program.exe" --simulate
}

export PKG_CONFIG_PATH="$dependencies/prefix/lib/pkgconfig"
cmake -S . -B build "${options[@]}" -DCMAKE_PREFIX_PATH="$prefix;$qt"
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure --parallel 4

if [[ -n $program ]]; then
    mkdir -p dist
    case $system in
    Linux) package_for_linux ;;
    Darwin) package_for_macos ;;
    MINGW*) package_for_windows ;;
    esac
    ls -l dist
fi
