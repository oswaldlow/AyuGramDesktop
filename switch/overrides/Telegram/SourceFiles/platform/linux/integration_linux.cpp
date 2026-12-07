/*
Nintendo Switch (Horizon) version of integration_linux.cpp: no D-Bus session,
no portal to watch the screen saver through.
*/
#include "platform/linux/integration_linux.h"

#include "platform/platform_integration.h"

namespace Platform {
namespace {

class HorizonIntegration final : public Integration {
};

} // namespace

std::unique_ptr<Integration> CreateIntegration() {
	return std::make_unique<HorizonIntegration>();
}

} // namespace Platform
