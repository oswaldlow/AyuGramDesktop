"""Adapts tg_owt (Telegram's WebRTC) to the Nintendo Switch.

Usage: python3 tg_owt-horizon.py <tg_owt checkout>
Each edit must match exactly once, so a tg_owt update that moves things
fails here, loudly, instead of building something half-patched.
"""
import os
import re
import sys

ROOT = sys.argv[1]


def edit(rel, old, new, count=1):
    path = os.path.join(ROOT, rel)
    with open(path, encoding='utf-8') as f:
        text = f.read()
    found = text.count(old)
    if found != count:
        sys.exit('%s: expected %d match(es) of %r, found %d'
                 % (rel, count, old[:60], found))
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text.replace(old, new))


# CMake does not count the Switch as UNIX. Saying it is gets the desktop
# platforms' choices: no X11 capture, POSIX sockets and threads.
edit('CMakeLists.txt',
     'set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT tg_owt)\n',
     'set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT tg_owt)\n'
     '\n'
     'if (CMAKE_SYSTEM_NAME STREQUAL "NintendoSwitch")\n'
     '    set(UNIX 1)\n'
     '    set(TG_OWT_HORIZON 1)\n'
     'endif()\n')

# No camera: the V4L2 capture code is replaced by one that finds none.
edit('CMakeLists.txt',
     'if (APPLE OR WIN32 OR UNIX)\n',
     'if (TG_OWT_HORIZON)\n'
     '    remove_target_sources(tg_owt ${webrtc_loc}\n'
     '        modules/video_capture/linux/device_info_linux.cc\n'
     '        modules/video_capture/linux/device_info_v4l2.cc\n'
     '        modules/video_capture/linux/video_capture_linux.cc\n'
     '        modules/video_capture/linux/video_capture_v4l2.cc\n'
     '    )\n'
     '    target_sources(tg_owt PRIVATE ${TG_OWT_HORIZON_DIR}/tg_owt-horizon-capture.cc)\n'
     'endif()\n'
     '\n'
     'if (APPLE OR WIN32 OR UNIX)\n')

# Byte order helpers: the Switch gets them from <endian.h> as Linux does
# (switch/deps/include/endian.h).
edit('src/rtc_base/byte_order.h',
     '#elif defined(WEBRTC_LINUX)\n#include <endian.h>\n',
     '#elif defined(WEBRTC_LINUX) || defined(__SWITCH__)\n#include <endian.h>\n')

# IPv6 prefixes: built from their bytes (see HorizonIn6 in tg_owt-horizon.h).
path = os.path.join(ROOT, 'src/rtc_base/ip_address.cc')
with open(path, encoding='utf-8') as f:
    text = f.read()
pattern = re.compile(
    r'static const in6_addr (\w+) =\s*\{\s*\{\{(.*?)\}\}\};', re.DOTALL)
text, found = pattern.subn(
    lambda m: 'static const in6_addr %s = HorizonIn6({%s});'
    % (m.group(1), m.group(2)), text)
if found < 6:
    sys.exit('ip_address.cc: expected the 6 IPv6 prefixes, found %d' % found)
with open(path, 'w', encoding='utf-8', newline='\n') as f:
    f.write(text)

print('tg_owt patched for the Switch')
