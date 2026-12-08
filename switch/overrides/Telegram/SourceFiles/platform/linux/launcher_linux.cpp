/*
Nintendo Switch (Horizon) version of launcher_linux.cpp.

There is no updater and no process to spawn. A relaunch (after a language
change, for example) asks the homebrew loader to start this same .nro again
once the app has quit.
*/
#include "platform/linux/launcher_linux.h"

#include "core/crash_reports.h"

// Only what is needed: the whole <switch.h> declares global names (Thread,
// Mutex, Event...) that clash with the app.
extern "C" {
#include <switch/types.h>
#include <switch/result.h>
#include <switch/runtime/env.h>
} // extern "C"

namespace Platform {

Launcher::Launcher(int argc, char *argv[])
: Core::Launcher(argc, argv) {
}

int Launcher::exec() {
	return Core::Launcher::exec();
}

bool Launcher::launchUpdater(UpdaterLaunch action) {
	if (action != UpdaterLaunch::JustRelaunch || !envHasNextLoad()) {
		return false;
	}
	const auto path = !arguments().isEmpty()
		? arguments().first()
		: (cExeDir() + cExeName());
	if (path.isEmpty()) {
		return false;
	}

	auto list = QStringList{ path };
	if (Logs::DebugEnabled()) {
		list.push_back(u"-debug"_q);
	}
	if (cDataFile() != u"data"_q) {
		list.push_back(u"-key"_q);
		list.push_back(cDataFile());
	}
	list.push_back(u"-noupdate"_q);
	list.push_back(u"-tosettings"_q);
	if (customWorkingDir()) {
		list.push_back(u"-workdir"_q);
		list.push_back(cWorkingDir());
	}
	auto quoted = QStringList();
	for (const auto &argument : list) {
		quoted.push_back(argument.contains(' ')
			? ('"' + argument + '"')
			: argument);
	}
	const auto pathUtf8 = path.toUtf8();
	const auto argv = quoted.join(' ').toUtf8();

	Logs::closeMain();
	CrashReports::Finish();
	return R_SUCCEEDED(envSetNextLoad(pathUtf8.constData(), argv.constData()));
}

} // namespace Platform
