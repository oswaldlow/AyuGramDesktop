// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: there is no D-Bus. Only the watcher type is kept, because the
// tray still holds one (never made) in a std::unique_ptr.
//
#include "base/platform/linux/base_linux_dbus_utilities.h"

namespace base::Platform::DBus {

struct ServiceWatcher::Private {
};

ServiceWatcher::ServiceWatcher(
		const GDBusConnection *connection,
		const std::string &service,
		Fn<void(
			const std::string &,
			const std::string &,
			const std::string &)> callback) {
}

ServiceWatcher::~ServiceWatcher() = default;

} // namespace base::Platform::DBus
