#include "screen_capturer_factory.h"

#include "screen_capturer_win.h"

namespace teledesk {

ScreenCapturer* ScreenCapturerFactory::Create() {
  return new ScreenCapturerWin();
}

}  // namespace teledesk
