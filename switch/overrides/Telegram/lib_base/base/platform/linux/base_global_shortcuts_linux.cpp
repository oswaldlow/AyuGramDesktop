// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_global_shortcuts_linux.h"

#include "base/global_shortcuts_generic.h"

#include <QtGui/QKeyEvent>

namespace base::Platform::GlobalShortcuts {

bool Available() {
	return false;
}

bool Allowed() {
	return false;
}

void Start(Fn<void(GlobalShortcutKeyGeneric descriptor, bool down)> process) {
}

void Stop() {
}

QString KeyName(GlobalShortcutKeyGeneric descriptor) {
	return QString();
}

bool IsToggleFullScreenKey(not_null<QKeyEvent*> e) {
	return false;
}

} // namespace base::Platform::GlobalShortcuts
