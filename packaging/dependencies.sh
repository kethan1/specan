#!/usr/bin/env bash
# Usage: packaging/dependencies.sh PREFIX [hackrf|bladerf]
#
# Builds the libraries that are linked into a package, so that it runs on systems without them or
# with older versions. On Windows, MSYS2 provides all of them except for libbladeRF.

set -euo pipefail

prefix=$1
radio=${2:-}
jobs=$(getconf _NPROCESSORS_ONLN)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# The same as in build.sh.
export MACOSX_DEPLOYMENT_TARGET=13.3
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig"
export CMAKE_BUILD_TYPE=Release CMAKE_PREFIX_PATH="$prefix"

# fetch URL SHA256 unpacks an archive and enters its directory.
fetch() {
    curl -fsSL --retry 3 -o "$work/archive" "$1"
    if command -v sha256sum >/dev/null; then
        echo "$2  $work/archive" | sha256sum -c -
    else
        echo "$2  $work/archive" | shasum -a 256 -c -
    fi
    mkdir "$work/source"
    tar -xf "$work/archive" -C "$work/source" --strip-components 1
    cd "$work/source"
}

leave() {
    cd /
    rm -rf "$work/source"
}

build_with_cmake() {
    cmake -S "$1" -B build -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib \
        -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_POLICY_VERSION_MINIMUM=3.5 "${@:2}"
    cmake --build build --parallel "$jobs"
    cmake --install build
}

build_with_autotools() {
    ./configure --prefix="$prefix" --disable-shared --enable-static --with-pic "$@"
    make -j"$jobs"
    make install
}

build_fftw() {
    fetch https://www.fftw.org/fftw-3.3.11.tar.gz \
        5630c24cdeb33b131612f7eb4b1a9934234754f9f388ff8617458d0be6f239a1
    # The fastest of these is chosen while running.
    local kernels=(--enable-sse2 --enable-avx --enable-avx2)
    if [[ $(uname -m) == a* ]]; then
        kernels=(--enable-neon)
    fi
    build_with_autotools --enable-single --disable-fortran --enable-portable-binary \
        "${kernels[@]}"
    leave
}

build_libusb() {
    fetch https://github.com/libusb/libusb/releases/download/v1.0.30/libusb-1.0.30.tar.bz2 \
        fea36f34f9156400209595e300840767ab1a385ede1dc7ee893015aea9c6dbaf
    build_with_autotools --disable-udev
    leave
    # On macOS, these are the frameworks that anything needs that contains libusb.
    LDFLAGS=$(pkg-config --static --libs-only-other libusb-1.0)
    export LDFLAGS
}

build_catch2() {
    fetch https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz \
        d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
    build_with_cmake . -DBUILD_TESTING=OFF -DCATCH_INSTALL_DOCS=OFF -DCMAKE_CXX_STANDARD=20
    leave
}

build_hackrf() {
    fetch https://github.com/greatscottgadgets/hackrf/releases/download/v2026.01.3/hackrf-2026.01.3.tar.xz \
        d2b76a1115d9b4df648c29efb2f3c8e80009b7cf9a8adf37abbfdba72101b086
    build_with_cmake host/libhackrf -DINSTALL_UDEV_RULES=OFF
    leave
    # Leaves only the static library, which has to come with those it depends on.
    rm -f "$prefix"/lib/libhackrf*.so* "$prefix"/lib/libhackrf*.dylib
    local package=$prefix/lib/pkgconfig/libhackrf.pc
    sed "s|^Libs:.*|& $(pkg-config --static --libs libusb-1.0)|" "$package" >"$work/package"
    cp "$work/package" "$package"
}

build_bladerf() {
    git clone -q --depth 1 --branch 2025.10 https://github.com/Nuand/bladeRF "$work/source"
    cd "$work/source"
    [[ $(git rev-parse HEAD) == fcf9423325ae49f5fdd2e5b52ab68bfc2576ad47 ]]
    git submodule --quiet update --init --depth 1 thirdparty/analogdevicesinc/no-OS
    # Leaves out everything besides the library.
    grep -vE '^add_subdirectory\((common|misc|utilities)\)' host/CMakeLists.txt >"$work/lists"
    cp "$work/lists" host/CMakeLists.txt
    local options=(-DTEST_LIBBLADERF=OFF -DBUILD_DOCUMENTATION=OFF -DTREAT_WARNINGS_AS_ERRORS=OFF
        -DLIBUSB_SKIP_VERSION_CHECK=ON -DCMAKE_INSTALL_NAME_DIR="$prefix/lib")
    if [[ $(uname) == MINGW* ]]; then
        options+=(-DLIBUSB_PATH="$(cygpath -m "$MINGW_PREFIX")")
    fi
    build_with_cmake host "${options[@]}"
    leave
}

if [[ $(uname) != MINGW* ]]; then
    build_fftw
    build_catch2
    if [[ -n $radio ]]; then
        build_libusb
    fi
fi
case $radio in
hackrf) [[ $(uname) == MINGW* ]] || build_hackrf ;;
bladerf) build_bladerf ;;
esac
