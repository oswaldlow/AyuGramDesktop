// POSIX calls newlib declares but Horizon does not provide, for the
// libraries linked into AyuGram Desktop (Qt: sigaction; SQLite: fchown;
// WebRTC: pipe).
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

extern "C" {

// No signals on Horizon: nothing to install, nothing was installed.
int sigaction(int sig, const struct sigaction *act, struct sigaction *old) {
	(void)sig;
	(void)act;
	if (old) {
		memset(old, 0, sizeof(*old));
	}
	return 0;
}

// No file owners on the SD card.
int fchown(int fd, uid_t owner, gid_t group) {
	(void)fd;
	(void)owner;
	(void)group;
	return 0;
}

// No pipes either: a connected pair of loopback TCP sockets does the same
// for WebRTC, which only writes a byte to one end to wake a select() or
// poll() on the other.
int pipe(int fds[2]) {
	const auto listener = socket(AF_INET, SOCK_STREAM, 0);
	if (listener < 0) {
		return -1;
	}
	auto address = sockaddr_in();
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	address.sin_port = 0;
	auto length = socklen_t(sizeof(address));
	if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address))
		|| listen(listener, 1)
		|| getsockname(
			listener,
			reinterpret_cast<sockaddr*>(&address),
			&length)) {
		const auto error = errno;
		close(listener);
		errno = error;
		return -1;
	}
	const auto writer = socket(AF_INET, SOCK_STREAM, 0);
	if (writer < 0
		|| connect(
			writer,
			reinterpret_cast<sockaddr*>(&address),
			sizeof(address))) {
		const auto error = errno;
		if (writer >= 0) {
			close(writer);
		}
		close(listener);
		errno = error;
		return -1;
	}
	const auto reader = accept(listener, nullptr, nullptr);
	const auto error = errno;
	close(listener);
	if (reader < 0) {
		close(writer);
		errno = error;
		return -1;
	}
	auto one = 1;
	setsockopt(writer, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
	fds[0] = reader;
	fds[1] = writer;
	return 0;
}

} // extern "C"
