#include "speaker_capturer_factory.h"

#include "speaker_capturer_linux.h"

namespace teledesk {

SpeakerCapturer* SpeakerCapturerFactory::Create() {
  return new SpeakerCapturerLinux();
}

}  // namespace teledesk
