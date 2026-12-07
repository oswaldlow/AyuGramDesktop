// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/platform/linux/base_info_linux.h"

#include <QtCore/QJsonObject>
#include <QtCore/QLocale>
#include <QtCore/QDate>

namespace Platform {

QString DeviceModelPretty() {
	return u"Nintendo Switch"_q;
}

QString SystemVersionPretty() {
	return u"Horizon"_q;
}

QString SystemCountry() {
	return QLocale::system().name().split('_').last();
}

QString SystemLanguage() {
	const auto system = QLocale::system();
	const auto languages = system.uiLanguages();
	return languages.isEmpty()
		? system.name().split('_').first()
		: languages.front();
}

QDate WhenSystemBecomesOutdated() {
	return QDate();
}

int AutoUpdateVersion() {
	return 6;
}

QString AutoUpdateKey() {
	return "linux";
}

QString GetLibcName() {
	return u"newlib"_q;
}

QString GetLibcVersion() {
	return QString();
}

QString GetWindowManager() {
	return QString();
}

bool IsX11() {
	return false;
}

bool IsWayland() {
	return false;
}

bool IsXwayland() {
	return false;
}

void Start(QJsonObject options) {
}

void Finish() {
}

} // namespace Platform
