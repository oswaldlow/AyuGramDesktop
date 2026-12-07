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

# ── tlottie stand-in (see tlottie-stub/tlottie.h) ───────────────────────────
if [ ! -f "$DEPS_PREFIX/lib/libtlottie.a" ]; then
    echo "== tlottie (stand-in)"
    mkdir -p "$WORK/tlottie" "$DEPS_PREFIX/include/tlottie"
    aarch64-none-elf-gcc $ARCH -O2 -c "$HERE/tlottie-stub/tlottie.c" -o "$WORK/tlottie/tlottie.o"
    aarch64-none-elf-ar rcs "$DEPS_PREFIX/lib/libtlottie.a" "$WORK/tlottie/tlottie.o"
    cp "$HERE/tlottie-stub/tlottie.h" "$DEPS_PREFIX/include/tlottie/tlottie.h"
fi

echo "== deps in $DEPS_PREFIX"
ls -R "$DEPS_PREFIX/lib"
