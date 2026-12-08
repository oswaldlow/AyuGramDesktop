// Nintendo Switch: no camera for homebrew, so video calls send no video.
// Stands in for modules/video_capture/linux/{video_capture,device_info}_linux.cc.
#include "modules/video_capture/video_capture_impl.h"
#include "modules/video_capture/video_capture_options.h"

namespace webrtc {
namespace videocapturemodule {

rtc::scoped_refptr<VideoCaptureModule> VideoCaptureImpl::Create(
		const char* deviceUniqueId) {
	return nullptr;
}

rtc::scoped_refptr<VideoCaptureModule> VideoCaptureImpl::Create(
		VideoCaptureOptions* options,
		const char* deviceUniqueId) {
	return nullptr;
}

VideoCaptureModule::DeviceInfo* VideoCaptureImpl::CreateDeviceInfo() {
	return nullptr;
}

VideoCaptureModule::DeviceInfo* VideoCaptureImpl::CreateDeviceInfo(
		VideoCaptureOptions* options) {
	return nullptr;
}

}  // namespace videocapturemodule
}  // namespace webrtc
