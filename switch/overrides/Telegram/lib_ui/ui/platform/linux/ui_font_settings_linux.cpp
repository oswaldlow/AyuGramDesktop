// Nintendo Switch (Horizon) version of ui_font_settings_linux.cpp: there is
// no desktop to ask, so fonts render with grey antialiasing and slight
// hinting, which reads well on the 720p panel.
#include "ui/platform/linux/ui_font_settings_linux.h"

#include <rpl/never.h>

namespace Ui::Platform {

FontRenderSettings FontSettings() {
	return {
		.antialias = FontAntialias::Grayscale,
		.hinting = FontHinting::Slight,
	};
}

rpl::producer<> FontSettingsChanges() {
	return rpl::never<>();
}

} // namespace Ui::Platform
