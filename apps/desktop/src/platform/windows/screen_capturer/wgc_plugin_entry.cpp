#include <mutex>

#include "captured_cursor_state.h"
#include "path_manager.h"
#include "rd_log.h"
#include "screen_capturer_wgc.h"
#include "wgc_plugin_api.h"

namespace {

void InitializePluginLogger() {
  static std::once_flag once;
  std::call_once(once, []() {
    teledesk::PathManager path_manager("TeleDesk");
    teledesk::InitLogger(path_manager.GetLogPath(), "teledesk-wgc");
  });
}

}  // namespace

extern "C" {

teledesk::ScreenCapturer* TeleDeskCreateWgcCapturer() {
  return TeleDeskCreateWgcCapturerWithFrameRate(nullptr, nullptr);
}

teledesk::ScreenCapturer* TeleDeskCreateWgcCapturerWithFrameRate(
    TeleDeskWgcReadFrameRate read_rate, const void* context) {
  InitializePluginLogger();
  return new teledesk::ScreenCapturerWgc(read_rate, context);
}

void TeleDeskDestroyWgcCapturer(teledesk::ScreenCapturer* capturer) {
  delete capturer;
}

int TeleDeskSetWgcCursorCapture(teledesk::ScreenCapturer* capturer, bool enabled) {
  return static_cast<teledesk::ScreenCapturerWgc*>(capturer)->SetCursorCapture(enabled);
}

void TeleDeskSetWgcPointerRefresh(teledesk::ScreenCapturer* capturer, bool enabled) {
  static_cast<teledesk::ScreenCapturerWgc*>(capturer)->SetPointerRefresh(enabled);
}

bool TeleDeskWgcFrameIsRepeat() {
  return teledesk::current_capture_frame.repeated;
}

bool TeleDeskWgcFrameCapturesCursor() {
  return teledesk::current_capture_frame.cursor_embedded;
}
}
