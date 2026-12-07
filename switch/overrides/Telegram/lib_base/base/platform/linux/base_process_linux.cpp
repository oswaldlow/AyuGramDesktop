// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_process_linux.h"

namespace base::Platform {

void ActivateProcessWindow(int64 pid, WId windowId) {
}

void ActivateThisProcessWindow(WId windowId) {
}

} // namespace base::Platform
