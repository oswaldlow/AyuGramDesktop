/*
Nintendo Switch (Horizon) version of file_utilities_linux.cpp: there are no
other apps to open a file with.
*/
#include "platform/linux/file_utilities_linux.h"

namespace Platform {
namespace File {
namespace Unfused {

bool UnsafeShowOpenWith(const QString &filepath) {
	return false;
}

} // namespace Unfused
} // namespace File
} // namespace Platform
