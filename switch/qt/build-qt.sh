#!/bin/bash
# Builds Qt 6 (qtbase) for the Nintendo Switch: devkitA64 + libnx, static.
#
#   QT_VERSION   the Qt release, the same one AyuGram Desktop builds with
#   QT_HOST      a desktop Qt of the same version (moc, rcc, uic...); fetched
#                with aqtinstall when missing
#   QT_PREFIX    where the Switch Qt is installed
#
# Runs inside the devkitpro/devkita64 container.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
QT_VERSION=${QT_VERSION:-6.11.2}
QT_HOST=${QT_HOST:-/opt/qt-host/$QT_VERSION/gcc_64}
QT_PREFIX=${QT_PREFIX:-/opt/qt-switch}
DEPS_PREFIX=${DEPS_PREFIX:-/opt/switch-deps}   # OpenSSL (switch/deps)
WORK=${WORK:-/tmp/qt-build}
JOBS=${JOBS:-$(nproc)}

mkdir -p "$WORK"

if [ ! -x "$QT_HOST/libexec/moc" ]; then
    echo "== host Qt $QT_VERSION (aqtinstall)"
    python3 -m pip install --quiet --break-system-packages aqtinstall 2>/dev/null \
        || python3 -m pip install --quiet aqtinstall
    python3 -m aqt install-qt linux desktop "$QT_VERSION" linux_gcc_64 -O /opt/qt-host
fi

if [ ! -d "$WORK/qtbase" ]; then
    echo "== qtbase $QT_VERSION"
    git clone -q --depth 1 -b "v$QT_VERSION" https://github.com/qt/qtbase.git "$WORK/qtbase"
    git -C "$WORK/qtbase" apply "$HERE/qtbase-$QT_VERSION-horizon.patch"
fi
# The horizon platform plugin (display, touch, controller, keyboard).
rm -rf "$WORK/qtbase/src/plugins/platforms/horizon"
cp -r "$HERE/horizon" "$WORK/qtbase/src/plugins/platforms/horizon"

echo "== configure"
cmake -S "$WORK/qtbase" -B "$WORK/build" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/Switch.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$QT_PREFIX" \
    -DQT_HOST_PATH="$QT_HOST" \
    -DQT_QMAKE_TARGET_MKSPEC=devices/horizon-switch-g++ \
    -DBUILD_SHARED_LIBS=OFF \
    -DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF -DQT_BUILD_BENCHMARKS=OFF \
    -DQT_QPA_PLATFORMS=horizon -DQT_QPA_DEFAULT_PLATFORM=horizon \
    -DINPUT_freetype=qt -DINPUT_harfbuzz=qt -DINPUT_libpng=qt -DINPUT_libjpeg=qt \
    -DINPUT_pcre=qt -DINPUT_doubleconversion=qt \
    -DFEATURE_memrchr=OFF -DFEATURE_largefile=OFF \
    -DFEATURE_system_zlib=OFF -DFEATURE_system_libb2=OFF \
    -DFEATURE_zstd=OFF -DFEATURE_brotli=OFF \
    -DINPUT_opengl=es2 -DHAVE_GLESv2=ON -DFEATURE_egl=OFF -DFEATURE_vulkan=OFF \
    -DGLESv2_LIBRARY=/opt/devkitpro/portlibs/switch/lib/libGLESv2.a \
    -DGLESv2_INCLUDE_DIR=/opt/devkitpro/portlibs/switch/include \
    -DFEATURE_xcb=OFF -DFEATURE_xlib=OFF -DFEATURE_xkbcommon=OFF \
    -DFEATURE_fontconfig=OFF -DFEATURE_glib=OFF -DFEATURE_icu=OFF \
    -DFEATURE_dbus=OFF -DFEATURE_sql=OFF -DFEATURE_testlib=OFF \
    -DFEATURE_printsupport=OFF -DFEATURE_cups=OFF \
    -DFEATURE_openssl_linked=ON -DOPENSSL_ROOT_DIR="$DEPS_PREFIX" -DOPENSSL_USE_STATIC_LIBS=ON \
    -DFEATURE_dtls=OFF -DFEATURE_sctp=OFF -DFEATURE_libproxy=OFF -DFEATURE_gssapi=OFF \
    -DFEATURE_localserver=OFF -DFEATURE_dnslookup=OFF -DFEATURE_getifaddrs=OFF \
    -DFEATURE_ipv6ifname=OFF -DFEATURE_networklistmanager=OFF -DFEATURE_networkinterface=OFF \
    -DFEATURE_process=OFF -DFEATURE_sharedmemory=OFF -DFEATURE_systemsemaphore=OFF \
    -DFEATURE_filesystemwatcher=OFF -DFEATURE_library=OFF -DFEATURE_dlopen=OFF \
    -DFEATURE_relocatable=OFF -DFEATURE_inotify=OFF -DFEATURE_forkfd_pidfd=OFF \
    -DFEATURE_evdev=OFF -DFEATURE_libinput=OFF -DFEATURE_tslib=OFF -DFEATURE_mtdev=OFF \
    -DFEATURE_libudev=OFF -DFEATURE_linuxfb=OFF -DFEATURE_vnc=OFF -DFEATURE_eglfs=OFF \
    -DFEATURE_directfb=OFF -DFEATURE_kms=OFF -DFEATURE_gbm=OFF \
    -DFEATURE_backtrace=OFF -DFEATURE_journald=OFF -DFEATURE_syslog=OFF \
    -DFEATURE_sessionmanager=OFF -DFEATURE_accessibility_atspi_bridge=OFF \
    -DFEATURE_androiddeployqt=OFF -DFEATURE_qmake=OFF \
    2>&1 | tee "$WORK/configure.log" | grep -E "^(--|CMake (Error|Warning))|Error" || true
[ "${PIPESTATUS[0]}" -eq 0 ] || { tail -80 "$WORK/configure.log"; exit 1; }

echo "== build"
if ! cmake --build "$WORK/build" --parallel "$JOBS" -- -k 0 > "$WORK/build.log" 2>&1; then
    echo "Qt build failed. Errors:"
    grep -E "error:|Error [0-9]|undefined reference|multiple definition|ninja: " "$WORK/build.log" | sort -u | head -150 || true
    echo "---- first failing commands"
    grep -B2 -A25 -m8 "^FAILED:" "$WORK/build.log" | head -400 || true
    echo "---- end of build log"
    tail -60 "$WORK/build.log"
    exit 1
fi
cmake --install "$WORK/build" > /dev/null
echo "== installed qtbase to $QT_PREFIX"

echo "== qtsvg $QT_VERSION"
if [ ! -d "$WORK/qtsvg" ]; then
    git clone -q --depth 1 -b "v$QT_VERSION" https://github.com/qt/qtsvg.git "$WORK/qtsvg"
fi
"$QT_PREFIX/bin/qt-cmake" -S "$WORK/qtsvg" -B "$WORK/build-svg" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DQT_HOST_PATH="$QT_HOST" \
    -DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF > "$WORK/svg-configure.log" 2>&1 \
    || { tail -60 "$WORK/svg-configure.log"; exit 1; }
cmake --build "$WORK/build-svg" --parallel "$JOBS" > "$WORK/svg-build.log" 2>&1 \
    || { grep -E "error:|undefined" "$WORK/svg-build.log" | head -60 || true; tail -40 "$WORK/svg-build.log"; exit 1; }
cmake --install "$WORK/build-svg" > /dev/null
echo "== installed qtsvg"
