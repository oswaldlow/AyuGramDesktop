// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_url_scheme_linux.h"

namespace base::Platform {

bool CheckUrlScheme(const UrlSchemeDescriptor &descriptor) {
	return true;
}

void RegisterUrlScheme(const UrlSchemeDescriptor &descriptor) {
}

void UnregisterUrlScheme(const UrlSchemeDescriptor &descriptor) {
}

} // namespace base::Platform
