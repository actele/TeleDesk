#ifndef TELEDESK_COMMON_WINDOWS_INPUT_MARKER_H_
#define TELEDESK_COMMON_WINDOWS_INPUT_MARKER_H_

#include <cstdint>

namespace teledesk {

// SendInput copies dwExtraInfo into KBDLLHOOKSTRUCT. Tag TeleDesk-generated
// keyboard input so the controller hook can ignore only its own injections
// while still accepting input from accessibility tools or remote sessions.
inline constexpr std::uintptr_t kInjectedKeyboardInputMarker = 0x4353444B;
inline constexpr std::uintptr_t kInjectedMouseInputMarker = 0x4353444D;

}  // namespace teledesk

#endif  // TELEDESK_COMMON_WINDOWS_INPUT_MARKER_H_
