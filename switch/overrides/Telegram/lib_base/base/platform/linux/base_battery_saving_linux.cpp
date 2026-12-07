// Nintendo Switch (Horizon) version of the Linux file of the same name in
// lib_base: no GLib, D-Bus, X11 or Wayland.
//
#include "base/battery_saving.h"

namespace base::Platform {
namespace {

class BatterySaving final : public AbstractBatterySaving {
public:
	std::optional<bool> enabled() const override {
		return std::nullopt;
	}
};

} // namespace

std::unique_ptr<AbstractBatterySaving> CreateBatterySaving(
		Fn<void()> changedCallback) {
	return std::make_unique<BatterySaving>();
}

} // namespace base::Platform
