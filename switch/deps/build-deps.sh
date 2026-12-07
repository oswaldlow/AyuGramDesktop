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

echo "== deps in $DEPS_PREFIX"
ls "$DEPS_PREFIX/lib"
