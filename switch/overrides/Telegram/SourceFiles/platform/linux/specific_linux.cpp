/*
Nintendo Switch (Horizon) version of specific_linux.cpp: no desktop session,
no autostart, no tray, no other apps; the data lives on the SD card.
*/
#include "platform/linux/specific_linux.h"

#include "base/platform/base_platform_info.h"
#include "core/launcher.h"
#include "core/sandbox.h"
#include "core/application.h"
#include "data/data_location.h"
#include "window/window_controller.h"

#include <QtWidgets/QApplication>
#include <QtCore/QDir>

#include <sys/stat.h>
#include <cstdio>
#include <unistd.h>

namespace Platform {

void SetApplicationIcon(const QIcon &icon) {
	QApplication::setWindowIcon(icon);
}

QString SingleInstanceLocalServerName(const QString &hash) {
	return hash + '-' + QCoreApplication::applicationName();
}

#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
std::optional<bool> IsDarkMode() {
	return std::nullopt;
}
#endif // Qt < 6.5.0

bool AutostartSupported() {
	return false;
}

void AutostartToggle(bool enabled, Fn<void(bool)> done) {
	if (done) {
		done(false);
	}
}

bool AutostartSkip() {
	return true;
}

bool TrayIconSupported() {
	return false;
}

bool SkipTaskbarSupported() {
	return false;
}

QString ExecutablePathForShortcuts() {
	return cExeDir() + cExeName();
}

} // namespace Platform

QString psAppDataPath() {
	// No "sdmc:" here: Qt takes "sdmc:/..." for a relative path and puts
	// the working directory in front, and newlib then dereferences an
	// unknown device ("/switch/sdmc") in mkdir(). Paths with no device go
	// to the SD card, libnx's default device.
	return u"/switch/AyuGram/"_q;
}

int psCleanup() {
	return 0;
}

int psFixPrevious() {
	return 0;
}

namespace Platform {

void start() {
	QGuiApplication::setDesktopFileName(u"com.ayugram.desktop"_q);
	QDir().mkpath(psAppDataPath());
}

void finish() {
}

PermissionStatus GetPermissionStatus(PermissionType type) {
	return PermissionStatus::Granted;
}

void RequestPermission(PermissionType type, Fn<void(PermissionStatus)> resultCallback) {
	resultCallback(PermissionStatus::Granted);
}

void OpenSystemSettingsForPermission(PermissionType type) {
}

bool OpenSystemSettings(SystemSettingsType type) {
	return false;
}

void NewVersionLaunched(int oldVersion) {
}

QImage DefaultApplicationIcon() {
	return Window::Logo();
}

void ActivateThisProcess() {
}

QString ApplicationIconName() {
	return u"com.ayugram.desktop"_q;
}

void LaunchMaps(const Data::LocationPoint &point, Fn<void()> fail) {
	fail();
}

namespace ThirdParty {

void start() {
}

} // namespace ThirdParty

} // namespace Platform

void psSendToMenu(bool send, bool silent) {
}

bool linuxMoveFile(const char *from, const char *to) {
	// Same file system on the SD card: a rename is enough, else copy.
	if (!rename(from, to)) {
		return true;
	}
	FILE *ffrom = fopen(from, "rb"), *fto = fopen(to, "wb");
	if (!ffrom) {
		if (fto) fclose(fto);
		return false;
	}
	if (!fto) {
		fclose(ffrom);
		return false;
	}
	static const int BufSize = 65536;
	static char buf[BufSize];
	auto ok = true;
	while (size_t size = fread(buf, 1, BufSize, ffrom)) {
		if (fwrite(buf, 1, size, fto) != size) {
			ok = false;
			break;
		}
	}
	fclose(ffrom);
	if (fclose(fto) != 0) {
		ok = false;
	}
	return ok && !unlink(from);
}
