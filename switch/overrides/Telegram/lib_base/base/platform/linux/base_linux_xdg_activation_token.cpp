// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_linux_xdg_activation_token.h"

namespace base::Platform {

void RunWithXdgActivationToken(Fn<void(QString)> callback) {
	callback(QString());
}

QString XdgActivationToken() {
	return QString();
}

} // namespace base::Platform
