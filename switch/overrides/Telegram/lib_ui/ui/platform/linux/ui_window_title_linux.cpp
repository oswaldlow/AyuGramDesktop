// Nintendo Switch (Horizon) version of ui_window_title_linux.cpp: no window
// manager settings, a fixed layout with only the close button.
#include "ui/platform/linux/ui_window_title_linux.h"

namespace Ui {
namespace Platform {
namespace {

class TitleControlsLayoutImpl : public TitleControlsLayout {
public:
	TitleControlsLayoutImpl() : TitleControlsLayout(TitleLayout{
		.right = { TitleControl::Close },
	}) {
	}
};

} // namespace

std::shared_ptr<TitleControlsLayout> TitleControlsLayout::Create() {
	return std::make_shared<TitleControlsLayoutImpl>();
}

} // namespace Platform
} // namespace Ui
