#ifndef TELEDESK_PLATFORM_CLIPBOARD_BACKEND_H_
#define TELEDESK_PLATFORM_CLIPBOARD_BACKEND_H_

namespace teledesk::platform {

bool ClipboardMonitoring();
void HandleClipboardChange();
void RunClipboardMonitor(int check_interval_ms);
void WakeClipboardMonitor();

}  // namespace teledesk::platform

#endif  // TELEDESK_PLATFORM_CLIPBOARD_BACKEND_H_
