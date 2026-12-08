// Console services AyuGram Desktop needs before main(): libnx calls
// userAppInit() at startup and userAppExit() at exit. Kept in its own file:
// <switch.h> declares global Thread, Mutex and Event, which clash with the
// app's own names.
#include <switch.h>

extern "C" void userAppInit(void) {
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
}
