// Nintendo Switch (Horizon) version of language_linux.cpp: no language
// detection library, the text's language is left unknown.
#include "spellcheck/platform/linux/language_linux.h"

namespace Platform::Language {

LanguageId Recognize(QStringView text) {
	return {};
}

} // namespace Platform::Language
