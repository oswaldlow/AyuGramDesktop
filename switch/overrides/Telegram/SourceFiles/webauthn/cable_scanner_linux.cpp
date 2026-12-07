// Nintendo Switch (Horizon) version of cable_scanner_linux.cpp: homebrew
// cannot scan for Bluetooth LE adverts, so phone-as-passkey is unavailable.
#include "webauthn/cable_scanner.h"

namespace Platform::WebAuthn::Cable {
namespace {

class NoBleScanner final : public BleScanner {
public:
	bool start(
			std::function<void(QByteArray)> onAdvert,
			std::function<void(bool)> onAvailability) override {
		if (onAvailability) {
			onAvailability(false);
		}
		return false;
	}
	void stop() override {
	}
};

} // namespace

std::unique_ptr<BleScanner> MakeBleScanner() {
	return std::make_unique<NoBleScanner>();
}

} // namespace Platform::WebAuthn::Cable
