// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_last_input_linux.h"

namespace base::Platform {

std::optional<crl::time> LastUserInputTime() {
	return std::nullopt;
}

} // namespace base::Platform
