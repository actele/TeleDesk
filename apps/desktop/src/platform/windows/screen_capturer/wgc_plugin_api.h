/*
 * @Author: DI JUNKUN
 * @Date: 2026-03-20
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#ifndef _WGC_PLUGIN_API_H_
#define _WGC_PLUGIN_API_H_

#include "screen_capturer.h"

namespace teledesk {
class ScreenCapturer;
}

#if defined(_WIN32) && defined(TELEDESK_WGC_PLUGIN_BUILD)
#define TELEDESK_WGC_PLUGIN_API __declspec(dllexport)
#else
#define TELEDESK_WGC_PLUGIN_API
#endif

extern "C" {
using TeleDeskWgcReadFrameRate = int (*)(const void* context);
TELEDESK_WGC_PLUGIN_API teledesk::ScreenCapturer*
TeleDeskCreateWgcCapturer();
TELEDESK_WGC_PLUGIN_API void TeleDeskDestroyWgcCapturer(
    teledesk::ScreenCapturer* capturer);
// Optional extensions; they do not change ScreenCapturer's virtual ABI.
TELEDESK_WGC_PLUGIN_API teledesk::ScreenCapturer*
TeleDeskCreateWgcCapturerWithFrameRate(TeleDeskWgcReadFrameRate read_rate,
                                        const void* context);
TELEDESK_WGC_PLUGIN_API int TeleDeskSetWgcCursorCapture(
    teledesk::ScreenCapturer* capturer, bool enabled);
TELEDESK_WGC_PLUGIN_API bool TeleDeskWgcFrameCapturesCursor();
TELEDESK_WGC_PLUGIN_API bool TeleDeskWgcFrameIsRepeat();
TELEDESK_WGC_PLUGIN_API void TeleDeskSetWgcPointerRefresh(
    teledesk::ScreenCapturer* capturer, bool enabled);
}

#endif
