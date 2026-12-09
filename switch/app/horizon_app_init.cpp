// Console services AyuGram Desktop needs before main(): libnx calls
// userAppInit() at startup and userAppExit() at exit. Kept in its own file:
// <switch.h> declares global Thread, Mutex and Event, which clash with the
// app's own names.
#include <switch.h>

#include <string.h>

extern "C" {
extern int __system_argc;
extern char **__system_argv;
} // extern "C"

namespace {

// "sdmc:/switch/x" -> "/switch/x". Qt and SQLite take a path that does
// not start with '/' for a relative one, and libnx sends a path with no
// device to the SD card anyway.
void StripSdmc(char *path) {
	if (path && !strncmp(path, "sdmc:", 5)) {
		memmove(path, path + 5, strlen(path + 5) + 1);
		if (!*path) {
			strcpy(path, "/");
		}
	}
}

} // namespace

extern "C" char *__real_getcwd(char *buffer, size_t size);

// Linked with -Wl,--wrap=getcwd (cmake/horizon.cmake): every getcwd() in
// the app and its libraries gets the working directory with no "sdmc:".
extern "C" char *__wrap_getcwd(char *buffer, size_t size) {
	const auto result = __real_getcwd(buffer, size);
	StripSdmc(result);
	return result;
}

extern "C" void userAppInit(void) {
	// The executable's path, as Qt reads it from argv[0].
	if (__system_argc > 0) {
		StripSdmc(__system_argv[0]);
	}
	// OpenSSL seeds its random generator from here
	// (switch/deps/openssl-3.5-horizon.patch).
	csrngInitialize();
	// Network. Qt waits on its sockets from several threads (and calls add
	// WebRTC's), each wait holding a BSD session: more than the default 3.
	auto config = *socketGetDefaultInitConfig();
	config.num_bsd_sessions = 8;
	if (R_FAILED(socketInitialize(&config))) {
		socketInitializeDefault();
	}
	// The keyboard's dictionaries, in romfs:/ime.
	romfsInit();
}

extern "C" void userAppExit(void) {
	romfsExit();
	socketExit();
	csrngExit();
}
