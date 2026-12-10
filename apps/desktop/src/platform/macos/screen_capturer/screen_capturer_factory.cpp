#include "screen_capturer_factory.h"

#include "screen_capturer_sck.h"

namespace teledesk {

ScreenCapturer* ScreenCapturerFactory::Create() {
  return new ScreenCapturerSck();
}

}  // namespace teledesk
