/*
 * @Author: DI JUNKUN
 * @Date: 2026-04-21
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#ifndef _SESSION_HELPER_SHARED_H_
#define _SESSION_HELPER_SHARED_H_

#include <Windows.h>

#include <cstdint>
#include <string>

#include "secure_desktop_cursor_state.h"

namespace teledesk {

inline constexpr wchar_t kTeleDeskSessionHelperPipePrefix[] =
    L"\\\\.\\pipe\\TeleDeskSessionHelper-";
inline constexpr wchar_t kTeleDeskSecureInputHelperPipePrefix[] =
    L"\\\\.\\pipe\\TeleDeskSecureInputHelper-";
inline constexpr char kTeleDeskSessionHelperStatusCommand[] = "status";
inline constexpr char kTeleDeskSecureInputKeyboardCommandPrefix[] =
    "keyboard:";
inline constexpr char kTeleDeskSecureInputMouseCommandPrefix[] = "mouse:";
inline constexpr char kTeleDeskRelativeMouseCommandPrefix[] = "relative-mouse:";
// Local IPC flags following legacy mouse flags 0..8. Older helpers reject these
// instead of interpreting a high-resolution delta as a number of notches.
inline constexpr int kServicePreciseWheelVertical = 9;
inline constexpr int kServicePreciseWheelHorizontal = 10;
inline constexpr char kTeleDeskSecureInputCaptureCommandPrefix[] = "capture:";
inline constexpr char kTeleDeskSecureInputCaptureStartCommandPrefix[] =
    "capture-start:";
inline constexpr char kTeleDeskSecureInputCaptureStopCommand[] =
    "capture-stop";
inline constexpr DWORD kTeleDeskSecureInputPipeBufferBytes = 16 * 1024 * 1024;
inline constexpr wchar_t kTeleDeskSecureDesktopFrameMappingPrefix[] =
    L"Global\\TeleDeskSecureDesktopFrame-";
inline constexpr wchar_t kTeleDeskSecureDesktopFrameReadyEventPrefix[] =
    L"Global\\TeleDeskSecureDesktopFrameReady-";
inline constexpr uint32_t kTeleDeskSecureDesktopFrameMagic = 0x50444358;
// Version 3 distinguishes embedded, hidden and unavailable cursor states.
// The GUI and local session helper must be deployed together.
inline constexpr uint32_t kTeleDeskSecureDesktopFrameVersion = 3;

#pragma pack(push, 1)
struct TeleDeskSecureDesktopFrameHeader {
  uint32_t magic;
  uint32_t version;
  int32_t left;
  int32_t top;
  uint32_t width;
  uint32_t height;
  uint32_t payload_size;
  SecureDesktopCursorSnapshot cursor;
};

struct TeleDeskSecureDesktopSharedFrameHeader {
  uint32_t magic;
  uint32_t version;
  volatile uint32_t writing;
  uint32_t sequence;
  int32_t left;
  int32_t top;
  uint32_t width;
  uint32_t height;
  uint32_t payload_size;
  uint32_t buffer_size;
  SecureDesktopCursorSnapshot cursor;
};
#pragma pack(pop)

inline std::wstring GetTeleDeskSessionHelperPipeName(DWORD session_id) {
  return std::wstring(kTeleDeskSessionHelperPipePrefix) +
         std::to_wstring(session_id);
}

inline std::wstring GetTeleDeskSecureInputHelperPipeName(DWORD session_id) {
  return std::wstring(kTeleDeskSecureInputHelperPipePrefix) +
         std::to_wstring(session_id);
}

inline std::wstring GetTeleDeskSecureDesktopFrameMappingName(
    DWORD session_id) {
  return std::wstring(kTeleDeskSecureDesktopFrameMappingPrefix) +
         std::to_wstring(session_id);
}

inline std::wstring GetTeleDeskSecureDesktopFrameReadyEventName(
    DWORD session_id) {
  return std::wstring(kTeleDeskSecureDesktopFrameReadyEventPrefix) +
         std::to_wstring(session_id);
}

}  // namespace teledesk

#endif
