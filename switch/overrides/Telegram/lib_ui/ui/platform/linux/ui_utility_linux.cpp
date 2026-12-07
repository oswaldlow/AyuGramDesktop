// Nintendo Switch (Horizon) version of ui_utility_linux.cpp: one screen, no
// window manager, no X11 or Wayland.
#include "ui/platform/linux/ui_utility_linux.h"

#include <QtCore/QPoint>
#include <QtGui/QWindow>
#include <QtWidgets/QApplication>

namespace Ui {
namespace Platform {

bool IsApplicationActive() {
	return QApplication::activeWindow() != nullptr;
}

bool TranslucentWindowsSupported() {
	// The Horizon plugin composites every window itself, with alpha.
	return true;
}

void IgnoreAllActivation(not_null<QWidget*> widget) {
}

void ClearTransientParent(not_null<QWidget*> widget) {
}

void SetForeignTransientParent(
		not_null<QWidget*> widget,
		const ForeignParent &parent) {
}

bool WindowMarginsSupported() {
	return false;
}

void SetWindowMargins(not_null<QWidget*> widget, const QMargins &margins) {
}

void ShowWindowMenu(not_null<QWidget*> widget, const QPoint &point) {
}

} // namespace Platform
} // namespace Ui
