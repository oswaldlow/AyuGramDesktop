// Nintendo Switch (Horizon) version of webview_linux.cpp: there is no web
// engine for homebrew, so mini apps and web pages open nowhere and the app
// shows its usual "no web view" message.
#include "webview/platform/linux/webview_linux.h"

#include "base/random.h"

namespace Webview {

Available Availability() {
	return Available{
		.error = Available::Error::NoWebKitGTK,
		.details = "There is no web view on the Nintendo Switch.",
	};
}

bool HiddenSupported() {
	return false;
}

bool SupportsEmbedAfterCreate() {
	return false;
}

bool SeparateStorageIdSupported() {
	return false;
}

std::unique_ptr<Interface> CreateInstance(Config config) {
	return nullptr;
}

std::string GenerateStorageToken() {
	constexpr auto kSize = 16;
	auto result = std::string(kSize, ' ');
	base::RandomFill(result.data(), result.size());
	return result;
}

void ClearStorageDataByToken(const std::string &token) {
}

} // namespace Webview
