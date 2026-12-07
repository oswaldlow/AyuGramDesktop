/*
Nintendo Switch (Horizon) version of translate_provider_linux.cpp: there is
no local translation program to run, Telegram's own translation is used.
*/
#include "platform/linux/translate_provider_linux.h"

namespace Platform {

std::unique_ptr<Ui::TranslateProvider> CreateTranslateProvider() {
	return nullptr;
}

bool IsTranslateProviderAvailable() {
	return false;
}

} // namespace Platform
