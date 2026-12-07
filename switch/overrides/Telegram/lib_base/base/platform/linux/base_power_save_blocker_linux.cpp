// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_power_save_blocker_linux.h"

#include <QtGui/QWindow>

namespace base::Platform {

void BlockPowerSave(
		PowerSaveBlockType type,
		const QString &description,
		QPointer<QWindow> window) {
}

void UnblockPowerSave(PowerSaveBlockType type, QPointer<QWindow> window) {
}

} // namespace base::Platform
