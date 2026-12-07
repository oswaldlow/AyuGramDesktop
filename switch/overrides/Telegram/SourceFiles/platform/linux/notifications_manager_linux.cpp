/*
Nintendo Switch (Horizon) version of notifications_manager_linux.cpp: there
is no notification service, so the app's own in-window notifications are used.
*/
#include "platform/linux/notifications_manager_linux.h"

namespace Platform {
namespace Notifications {

bool SkipToastForCustom() {
	return false;
}

void MaybePlaySoundForCustom(Fn<void()> playSound) {
	playSound();
}

void MaybeFlashBounceForCustom(Fn<void()> flashBounce) {
	flashBounce();
}

bool WaitForInputForCustom() {
	return true;
}

bool Supported() {
	return false;
}

bool Enforced() {
	return false;
}

bool ByDefault() {
	return false;
}

bool VolumeSupported() {
	return true;
}

void Create(Window::Notifications::System *system) {
	// Supported() is false: the system keeps its custom manager.
	system->setManager([] {
		return std::unique_ptr<Window::Notifications::Manager>();
	});
}

} // namespace Notifications
} // namespace Platform
