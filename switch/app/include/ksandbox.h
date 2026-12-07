// KSandbox (kcoreaddons) for Horizon: a homebrew app is in no sandbox the
// desktop code knows about. Stands in for the real header, which needs
// QProcess; Qt for the Switch has no processes.
#pragma once

namespace KSandbox {

inline bool isInside() {
	return false;
}

inline bool isFlatpak() {
	return false;
}

inline bool isSnap() {
	return false;
}

} // namespace KSandbox
