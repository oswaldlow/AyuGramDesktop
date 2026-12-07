// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_screen_reader_state_linux.h"

namespace base::Platform {

struct LinuxScreenReaderState::Private {
};

LinuxScreenReaderState::LinuxScreenReaderState()
: _private(std::make_unique<Private>())
, _isActive(false) {
}

LinuxScreenReaderState::~LinuxScreenReaderState() = default;

void LinuxScreenReaderState::accessibilityActiveChanged(bool active) {
}

void LinuxScreenReaderState::refreshStatusProxy() {
}

void LinuxScreenReaderState::updateActive() {
}

bool LinuxScreenReaderState::active() const {
	return false;
}

rpl::producer<bool> LinuxScreenReaderState::activeValue() const {
	return _isActive.value();
}

} // namespace base::Platform
