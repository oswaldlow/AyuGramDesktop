// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_haptic_linux.h"

namespace base::Platform {

void Haptic() {
}

bool IsSwipeBackEnabled() {
	return false;
}

} // namespace base::Platform
