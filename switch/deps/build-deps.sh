#!/bin/bash
# Libraries AyuGram Desktop needs that devkitPro does not ship for the Switch,
# built static into $DEPS_PREFIX. Runs inside the devkitpro/devkita64
# container. (FFmpeg, Opus, OpenAL, zlib, LZ4, xxHash, minizip, JPEG, WebP,
# FreeType, HarfBuzz, Mesa GLES come from the container's portlibs.)
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
DEPS_PREFIX=${DEPS_PREFIX:-/opt/switch-deps}
WORK=${WORK:-/tmp/deps-build}
JOBS=${JOBS:-$(nproc)}
export PATH=/opt/devkitpro/devkitA64/bin:$PATH
ARCH="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -ftls-model=local-exec -fPIE -ffunction-sections -fdata-sections -D__SWITCH__"

mkdir -p "$WORK" "$DEPS_PREFIX"

# ── OpenSSL ─────────────────────────────────────────────────────────────────
OPENSSL_VERSION=3.5.10
if [ ! -f "$DEPS_PREFIX/lib/libcrypto.a" ]; then
    echo "== OpenSSL $OPENSSL_VERSION"
    cd "$WORK"
    curl -fsSL --retry 3 -o openssl.tar.gz \
        "https://github.com/openssl/openssl/releases/download/openssl-$OPENSSL_VERSION/openssl-$OPENSSL_VERSION.tar.gz"
    echo "809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03  openssl.tar.gz" | sha256sum -c -
    rm -rf openssl && mkdir openssl && tar -xzf openssl.tar.gz -C openssl --strip-components=1
    cd openssl
    patch -p1 < "$HERE/openssl-3.5-horizon.patch"
    CC=aarch64-none-elf-gcc AR=aarch64-none-elf-ar RANLIB=aarch64-none-elf-ranlib \
    ./Configure linux-aarch64 --prefix="$DEPS_PREFIX" --libdir=lib \
        --with-rand-seed=none no-shared no-dso no-engine no-module no-tests no-asm \
        no-async no-secure-memory no-ui-console no-posix-io no-sock no-dgram \
        -DNO_SYSLOG -I/opt/devkitpro/libnx/include $ARCH > configure.log 2>&1 \
        || { tail -40 configure.log; exit 1; }
    make -j"$JOBS" build_libs > build.log 2>&1 || { grep -E "error" build.log | head -40; tail -40 build.log; exit 1; }
    make install_dev > install.log 2>&1 || { tail -40 install.log; exit 1; }
fi

# CMake projects below cross-compile with devkitPro's toolchain file and find
# OpenSSL (above) in $DEPS_PREFIX.
cmake_switch() {
    local src=$1 build=$2; shift 2
    cmake -S "$src" -B "$build" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/Switch.cmake \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$DEPS_PREFIX" \
        -DCMAKE_PREFIX_PATH="$DEPS_PREFIX" \
        -DCMAKE_FIND_ROOT_PATH="$DEPS_PREFIX;/opt/devkitpro/portlibs/switch" \
        -DBUILD_SHARED_LIBS=OFF \
        -DCMAKE_C_STANDARD_INCLUDE_DIRECTORIES="$HERE/include;/opt/devkitpro/libnx/include;/opt/devkitpro/portlibs/switch/include" \
        -DCMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES="$HERE/include;/opt/devkitpro/libnx/include;/opt/devkitpro/portlibs/switch/include" \
        "$@" > "$build.configure.log" 2>&1 \
        || { tail -60 "$build.configure.log"; exit 1; }
    cmake --build "$build" --parallel "$JOBS" -- -k 0 > "$build.build.log" 2>&1 \
        || { grep -E "error|undefined" "$build.build.log" | sort -u | head -150 || true; tail -40 "$build.build.log"; exit 1; }
    cmake --install "$build" > /dev/null
}

# ── ada (URL parser; same version as the official Linux build) ──────────────
if [ ! -f "$DEPS_PREFIX/lib/libada.a" ]; then
    echo "== ada 3.2.4"
    rm -rf "$WORK/ada"
    git clone -q -b v3.2.4 --depth 1 https://github.com/ada-url/ada.git "$WORK/ada"
    cmake_switch "$WORK/ada" "$WORK/ada-build" \
        -DADA_TESTING=OFF -DADA_TOOLS=OFF -DADA_BENCHMARKS=OFF -DADA_INCLUDE_URL_PATTERN=OFF
fi

# ── tde2e (Telegram's end-to-end encryption, from TDLib) ────────────────────
TD_COMMIT=51743dfd01dff6179e2d8f7095729caa4e2222e9
if [ ! -f "$DEPS_PREFIX/lib/cmake/tde2e/tde2eConfig.cmake" ]; then
    echo "== tde2e (td $TD_COMMIT)"
    rm -rf "$WORK/td" && mkdir -p "$WORK/td"
    git -C "$WORK/td" init -q
    git -C "$WORK/td" remote add origin https://github.com/tdlib/td.git
    git -C "$WORK/td" fetch -q --depth 1 origin "$TD_COMMIT"
    git -C "$WORK/td" reset -q --hard FETCH_HEAD
    if [ -f "$HERE/td-horizon.patch" ]; then
        git -C "$WORK/td" apply "$HERE/td-horizon.patch"
    fi
    echo "   generating sources on the build machine"
    env -u CC -u CXX cmake -S "$WORK/td" -B "$WORK/td-host" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        > "$WORK/td-host.configure.log" 2>&1 || { tail -40 "$WORK/td-host.configure.log"; exit 1; }
    cmake --build "$WORK/td-host" --target prepare_cross_compiling --parallel "$JOBS" \
        > "$WORK/td-host.build.log" 2>&1 || { grep -E "error" "$WORK/td-host.build.log" | head -40; tail -40 "$WORK/td-host.build.log"; exit 1; }
    cmake_switch "$WORK/td" "$WORK/td-build" -DTD_E2E_ONLY=ON \
        -DOPENSSL_ROOT_DIR="$DEPS_PREFIX" -DOPENSSL_USE_STATIC_LIBS=ON \
        -DZLIB_LIBRARY=/opt/devkitpro/portlibs/switch/lib/libz.a \
        -DZLIB_INCLUDE_DIR=/opt/devkitpro/portlibs/switch/include
fi

# ── Boost.Regex, header-only (standalone mode needs no other Boost) ────────
if [ ! -f "$DEPS_PREFIX/include/boost-regex/boost/regex.hpp" ]; then
    echo "== Boost.Regex 1.90 (headers)"
    rm -rf "$WORK/boost-regex"
    git clone -q -b boost-1.90.0 --depth 1 https://github.com/boostorg/regex.git "$WORK/boost-regex"
    mkdir -p "$DEPS_PREFIX/include/boost-regex"
    cp -r "$WORK/boost-regex/include/boost" "$DEPS_PREFIX/include/boost-regex/"
fi

# ── Heavy libraries, tried in "soft" mode ──────────────────────────────────
# WebRTC (calls, voice messages) and OpenH264 are large ports. A failure is
# reported and the rest of the set is still cached, so AyuGram Desktop's own
# build goes on (with its calls code failing) while they are worked on.
soft() {
    local name=$1; shift
    if ( "$@" ); then
        echo "   $name: ok"
    else
        echo "::warning::$name did not build for the Switch (see the log above)"
    fi
}

# ── OpenH264 (H.264 for video calls, used by WebRTC) ───────────────────────
build_openh264() {
    set -euo pipefail
    echo "== OpenH264 2.6.0"
    rm -rf "$WORK/openh264"
    git clone -q -b v2.6.0 --depth 1 https://github.com/cisco/openh264.git "$WORK/openh264"
    cd "$WORK/openh264"
    make -j"$JOBS" OS=linux ARCH=arm64 USE_ASM=No \
        CC=aarch64-none-elf-gcc CXX=aarch64-none-elf-g++ AR=aarch64-none-elf-ar \
        CFLAGS_OPT="-O2" CFLAGS="$ARCH -I/opt/devkitpro/libnx/include -I$HERE/include \
            -D'pthread_attr_setscope(a,b)=0' -D'pthread_attr_setschedpolicy(a,b)=0'" \
        PREFIX="$DEPS_PREFIX" install-static -k > build.log 2>&1 \
        || { grep -E "error|undefined" build.log | sort -u | head -80; tail -20 build.log; return 1; }
}
if [ ! -f "$DEPS_PREFIX/lib/libopenh264.a" ]; then
    soft OpenH264 build_openh264
fi

# ── libvpx (VP8/VP9 for video calls; portlibs has 1.8, WebRTC needs 1.10+) ─
build_libvpx() {
    set -euo pipefail
    echo "== libvpx 1.15.2"
    rm -rf "$WORK/libvpx" "$WORK/libvpx-build"
    git clone -q -b v1.15.2 --depth 1 https://chromium.googlesource.com/webm/libvpx "$WORK/libvpx"
    # vpx_thread.c has a static sync() that clashes with newlib's unistd.h
    # one: rename libvpx's own (its definition, call and table entry).
    sed -i -e 's/^static int sync(/static int vpx_worker_sync(/' \
        -e 's/ok = sync(worker)/ok = vpx_worker_sync(worker)/' \
        -e 's/reset,   sync,/reset,   vpx_worker_sync,/' \
        "$WORK/libvpx/vpx_util/vpx_thread.c"
    mkdir -p "$WORK/libvpx-build"
    cd "$WORK/libvpx-build"
    CROSS=aarch64-none-elf- \
    CFLAGS="$ARCH -O2 -I/opt/devkitpro/libnx/include -I$HERE/include" \
    CXXFLAGS="$ARCH -O2 -I/opt/devkitpro/libnx/include -I$HERE/include" \
    "$WORK/libvpx/configure" --target=generic-gnu --prefix="$DEPS_PREFIX" \
        --enable-static --disable-shared --disable-examples --disable-tools \
        --disable-docs --disable-unit-tests --enable-vp8 --enable-vp9 \
        --disable-webm-io --disable-libyuv > configure.log 2>&1 \
        || { tail -40 configure.log; return 1; }
    make -j"$JOBS" > build.log 2>&1 \
        || { grep -E "error|undefined" build.log | sort -u | head -80; tail -20 build.log; return 1; }
    make install > /dev/null
}
if [ ! -f "$DEPS_PREFIX/lib/libvpx.a" ]; then
    soft libvpx build_libvpx
fi

# ── rnnoise (noise suppression in calls) ─────────────────────────────────
build_rnnoise() {
    set -euo pipefail
    echo "== rnnoise 0.1.1"
    rm -rf "$WORK/rnnoise"
    git clone -q -b v0.1.1 --depth 1 https://github.com/xiph/rnnoise.git "$WORK/rnnoise"
    cd "$WORK/rnnoise"
    for f in celt_lpc denoise kiss_fft pitch rnn rnn_data rnn_reader; do
        aarch64-none-elf-gcc $ARCH -O2 -Iinclude -c "src/$f.c" -o "src/$f.o"
    done
    mkdir -p "$DEPS_PREFIX/lib/pkgconfig" "$DEPS_PREFIX/include"
    rm -f "$DEPS_PREFIX/lib/librnnoise.a"
    aarch64-none-elf-ar rcs "$DEPS_PREFIX/lib/librnnoise.a" src/*.o
    cp include/rnnoise.h "$DEPS_PREFIX/include/"
    cat > "$DEPS_PREFIX/lib/pkgconfig/rnnoise.pc" <<PC
prefix=$DEPS_PREFIX
libdir=\${prefix}/lib
includedir=\${prefix}/include

Name: rnnoise
Description: RNN-based noise suppression
Version: 0.1.1
Libs: -L\${libdir} -lrnnoise -lm
Cflags: -I\${includedir}
PC
}
if [ ! -f "$DEPS_PREFIX/lib/librnnoise.a" ]; then
    soft rnnoise build_rnnoise
fi

# ── tg_owt (Telegram's WebRTC; same commit as the official Linux build) ────
OWT_COMMIT=5c5c71258777d0196dbb3a09cc37d2f56ead28ab
build_tg_owt() {
    set -euo pipefail
    echo "== tg_owt $OWT_COMMIT"
    rm -rf "$WORK/tg_owt" && mkdir -p "$WORK/tg_owt"
    git -C "$WORK/tg_owt" init -q
    git -C "$WORK/tg_owt" remote add origin https://github.com/desktop-app/tg_owt.git
    git -C "$WORK/tg_owt" fetch -q --depth 1 origin "$OWT_COMMIT"
    git -C "$WORK/tg_owt" reset -q --hard FETCH_HEAD
    git -C "$WORK/tg_owt" submodule update -q --init --recursive --depth 1
    python3 "$HERE/tg_owt-horizon.py" "$WORK/tg_owt"
    # tg_owt-horizon.h goes first into every source; the deps prefix has
    # OpenSSL (the packaged-build lookup gives libsrtp no include path).
    export CFLAGS="-include $HERE/tg_owt-horizon.h -I$DEPS_PREFIX/include"
    export CXXFLAGS="$CFLAGS"
    # devkitPro's aarch64-none-elf-pkg-config resets the search path to
    # portlibs only; the plain one with an explicit LIBDIR sees both.
    export PKG_CONFIG_PATH=""
    export PKG_CONFIG_SYSROOT_DIR=""
    export PKG_CONFIG_LIBDIR="$DEPS_PREFIX/lib/pkgconfig:/opt/devkitpro/portlibs/switch/lib/pkgconfig"
    cmake_switch "$WORK/tg_owt" "$WORK/tg_owt-build" \
        -DPKG_CONFIG_EXECUTABLE="$(command -v pkg-config)" \
        -DTG_OWT_HORIZON_DIR="$HERE" \
        -DTG_OWT_USE_X11=OFF -DTG_OWT_USE_PIPEWIRE=OFF -DTG_OWT_BUILD_AUDIO_BACKENDS=OFF
}
if [ ! -f "$DEPS_PREFIX/lib/libtg_owt.a" ]; then
    soft tg_owt build_tg_owt
fi

# ── tlottie stand-in (see tlottie-stub/tlottie.h) ───────────────────────────
# Cheap, so always rebuilt: a cached copy made from an older header would
# otherwise stay.
echo "== tlottie (stand-in)"
mkdir -p "$WORK/tlottie" "$DEPS_PREFIX/include/tlottie"
rm -f "$DEPS_PREFIX/lib/libtlottie.a"
aarch64-none-elf-gcc $ARCH -O2 -c "$HERE/tlottie-stub/tlottie.c" -o "$WORK/tlottie/tlottie.o"
aarch64-none-elf-ar rcs "$DEPS_PREFIX/lib/libtlottie.a" "$WORK/tlottie/tlottie.o"
cp "$HERE/tlottie-stub/tlottie.h" "$DEPS_PREFIX/include/tlottie/tlottie.h"

echo "== deps in $DEPS_PREFIX"
ls -R "$DEPS_PREFIX/lib"
