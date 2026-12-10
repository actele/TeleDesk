#include "screen_capturer_factory.h"

#include "screen_capturer_linux.h"

namespace teledesk {

ScreenCapturer* ScreenCapturerFactory::Create() {
  return new ScreenCapturerLinux();
}

}  // namespace teledesk
