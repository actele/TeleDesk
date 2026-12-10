#ifdef _WIN32
#ifdef TELEDESK_DEBUG
#pragma comment(linker, "/subsystem:\"console\"")
#else
#pragma comment(linker, "/subsystem:\"windows\" /entry:\"mainCRTStartup\"")
#endif
#endif

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <system_error>
#include <utility>

#ifdef _WIN32
#include <cstdio>

#include "platform/windows/autostart_task.h"
#include "platform/windows/executable_path.h"
#include "platform/windows/privacy/privacy_display_off.h"
#include "platform/windows/gui/slint_backend.h"
#include "platform/windows/gui/runtime/vb_cable_setup.h"
#include "platform/windows/runtime_daemon.h"
#include "platform/windows/service/autostart_control.h"
#include "platform/windows/virtual_display/usbmmidd_virtual_display.h"
#include "service_host.h"
#include "service_lifetime.h"
#include "shutdown_order.h"
#include "unattended_config.h"
#include "unattended_power.h"
#include "shared_identity.h"
#endif

#include "config_center.h"
#include "path_manager.h"
#include "platform/autostart_backend.h"
#include "platform/instance_activation.h"
#include "platform/single_instance.h"
#include "rd_log.h"
#include "render.h"
#if TELEDESK_HAS_UPDATER
#include "updater/update_platform.h"
#endif

#ifdef __linux__
#include "SimpleIni.h"
#include "platform/linux/headless/headless_console.h"
#include "platform/linux/headless/headless_session.h"
#include "platform/linux/privacy/privacy_guard.h"
#include "platform/linux/runtime_daemon.h"
#endif

#ifdef __APPLE__
#include "platform/macos/runtime_daemon.h"
#include "platform/macos/privacy/privacy_display_off.h"
#endif

#ifdef _WIN32
namespace {

void EnsureConsoleForCli() {
  static bool console_ready = false;
  if (console_ready) {
    return;
  }

  if (!AttachConsole(ATTACH_PARENT_PROCESS)) {
    DWORD error = GetLastError();
    if (error != ERROR_ACCESS_DENIED) {
      AllocConsole();
    }
  }

  FILE* stream = nullptr;
  freopen_s(&stream, "CONOUT$", "w", stdout);
  freopen_s(&stream, "CONOUT$", "w", stderr);
  freopen_s(&stream, "CONIN$", "r", stdin);
  SetConsoleOutputCP(CP_UTF8);
  console_ready = true;
}

void PrintServiceCliUsage() {
  std::cout
      << "TeleDesk service management commands\n"
      << "  --service-install    Install the sibling teledesk_service.exe\n"
      << "  --service-repair     Update the service path and restart it\n"
      << "  --service-uninstall  Remove the installed Windows service\n"
      << "  --service-start      Start the Windows service\n"
      << "  --service-stop       Stop the Windows service\n"
      << "  --service-sas        Ask the service to send Secure Attention "
         "Sequence\n"
      << "  --service-ping       Ping the service over named pipe IPC\n"
      << "  --service-status     Query service runtime status\n"
      << "  --service-help       Show this help\n";
  std::cout
      << "  --unattended-enable  Enable the shared device identity before login\n"
      << "  --unattended-disable Stop the machine host and disable boot "
         "startup\n"
      << "  --unattended-status  Show machine host status and connection "
         "credentials\n";
}

std::filesystem::path GetSiblingServiceExecutablePath() {
  return teledesk::platform::SiblingExecutablePath(L"teledesk_service.exe");
}

bool IsServiceCliCommand(const char* arg) {
  if (arg == nullptr) {
    return false;
  }

  return std::strcmp(arg, "--service-install") == 0 ||
         std::strcmp(arg, "--service-repair") == 0 ||
         std::strcmp(arg, "--unattended-enable") == 0 ||
         std::strcmp(arg, "--unattended-disable") == 0 ||
         std::strcmp(arg, "--unattended-status") == 0 ||
         std::strcmp(arg, "--purge-unattended-profile") == 0 ||
         std::strcmp(arg, "--purge-local-data") == 0 ||
         std::strcmp(arg, "--service-uninstall") == 0 ||
         std::strcmp(arg, "--service-start") == 0 ||
         std::strcmp(arg, "--service-stop") == 0 ||
         std::strcmp(arg, "--service-sas") == 0 ||
         std::strcmp(arg, "--service-ping") == 0 ||
         std::strcmp(arg, "--service-status") == 0 ||
         std::strcmp(arg, "--service-help") == 0;
}

void TryStartManagedWindowsService() {
  const auto service_path = GetSiblingServiceExecutablePath();
  const auto registration =
      teledesk::QueryTeleDeskServiceRegistration(service_path.wstring());
  if (registration != teledesk::ServiceRegistrationState::current) {
    // The optional portable service can be repaired from its existing prompt.
    // Never start a host belonging to a different copy on ordinary launch.
    return;
  }

  if (teledesk::SupportsServiceAutostart() && teledesk::IsUnattendedEnabled() &&
      !teledesk::IsSharedIdentityServiceConfigured()) {
    if (!teledesk::RepairTeleDeskService(service_path.wstring()))
      teledesk::get_logger()->warn("Could not prepare the service for shared-identity migration");
    return;
  }
  teledesk::StartTeleDeskService();
}

int HandleServiceCliCommand(const std::string& command) {
  EnsureConsoleForCli();

  if (command == "--service-help") {
    PrintServiceCliUsage();
    return 0;
  }

  if (command.rfind("--unattended-", 0) == 0) {
    if (!teledesk::IsAdministratorProcess()) {
      std::cerr << "Run this command from an administrator terminal.\n";
      return 1;
    }
    if (command == "--unattended-status") {
      std::cout << teledesk::ReadUnattendedStatus() << '\n';
      return 0;
    }
    const bool enabled = command == "--unattended-enable";
    std::string error;
    if (!teledesk::SetServiceAutostart(enabled, error)) {
      std::cerr << error << '\n';
      return 1;
    }
    std::cout << (enabled
        ? "Unattended host enabled for boot startup with the GUI's device ID and password.\n"
        : "Unattended host disabled.\n");
    return 0;
  }

  if (command == "--service-install" || command == "--service-repair") {
    std::filesystem::path service_path = GetSiblingServiceExecutablePath();
    if (service_path.empty()) {
      std::cerr << "Failed to locate teledesk_service.exe" << std::endl;
      return 1;
    }
    if (!std::filesystem::exists(service_path)) {
      std::cerr << "Service binary not found: " << service_path.string()
                << std::endl;
      return 1;
    }

    bool success = command == "--service-repair"
                       ? teledesk::RepairTeleDeskService(service_path.wstring())
                       : teledesk::InstallTeleDeskService(service_path.wstring());
    std::cout << (success ? "install ok" : "install failed") << std::endl;
    return success ? 0 : 1;
  }

  if (command == "--purge-unattended-profile" || command == "--purge-local-data") {
    teledesk::platform::SingleInstanceGuard gui;
    std::string error;
    if (gui.TryAcquire(teledesk::platform::InstanceRole::kClient, error) !=
            teledesk::platform::InstanceResult::kAcquired ||
        teledesk::SharedHostIdentity::GuiPresent() ||
        teledesk::QueryTeleDeskServiceRegistration(GetSiblingServiceExecutablePath().wstring()) !=
            teledesk::ServiceRegistrationState::not_installed) {
      std::cerr << "Close TeleDesk and remove its service before deleting the machine profile.\n";
      return 1;
    }
    const auto result = command == "--purge-local-data"
        ? teledesk::RemoveUninstallData()
        : teledesk::unattended_detail::RemovePrivateDirectory(teledesk::UnattendedDataPath());
    if (result) std::cerr << "Could not delete TeleDesk data (Win32 " << result << ").\n";
    return static_cast<int>(result);
  }

  if (command == "--service-uninstall") {
    bool success = teledesk::UninstallTeleDeskService();
    std::cout << (success ? "uninstall ok" : "uninstall failed") << std::endl;
    return success ? 0 : 1;
  }

  if (command == "--service-start") {
    bool success = teledesk::StartTeleDeskService();
    std::cout << (success ? "start ok" : "start failed") << std::endl;
    return success ? 0 : 1;
  }

  if (command == "--service-stop") {
    bool success = teledesk::StopTeleDeskService();
    std::cout << (success ? "stop ok" : "stop failed") << std::endl;
    return success ? 0 : 1;
  }

  if (command == "--service-sas") {
    std::cout << teledesk::QueryTeleDeskService("sas") << std::endl;
    return 0;
  }

  if (command == "--service-ping") {
    std::cout << teledesk::QueryTeleDeskService("ping") << std::endl;
    return 0;
  }

  if (command == "--service-status") {
    std::cout << teledesk::QueryTeleDeskService("status") << std::endl;
    return 0;
  }

  PrintServiceCliUsage();
  return 1;
}

}  // namespace
#endif

static bool HasArgument(int argc, char* argv[], const char* argument) {
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], argument) == 0) return true;
  }
  return false;
}

static teledesk::platform::InstanceResult AcquireInstance(
    teledesk::platform::SingleInstanceGuard& guard,
    teledesk::platform::InstanceRole role) {
  std::string error;
  const auto result = guard.TryAcquire(role, error);
  if (result == teledesk::platform::InstanceResult::kAlreadyRunning) {
    std::cerr << "TeleDesk is already running for this user.\n";
  } else if (result == teledesk::platform::InstanceResult::kError) {
    std::cerr << "TeleDesk cannot start: " << error << '\n';
  }
  return result;
}

static int ExitForExistingInstance(
    teledesk::platform::InstanceResult result, bool interactive_launch) {
  if (interactive_launch &&
      result == teledesk::platform::InstanceResult::kAlreadyRunning) {
    std::string error;
    if (!teledesk::platform::RequestInstanceActivation(error)) {
      std::cerr << error << '\n';
#ifdef _WIN32
      MessageBoxW(nullptr,
                  L"TeleDesk is already running, but its window could not be "
                  L"activated.\n\nIt may still be starting or be running in "
                  L"another Windows session. Please check the system tray.",
                  L"TeleDesk", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
#endif
    }
  }
  return result == teledesk::platform::InstanceResult::kAlreadyRunning ? 0 : 1;
}

static int RunApplication(int argc, char* argv[], bool login_launch) {
  // The instance guards are held before any configuration or logger is opened.
  auto path_manager = std::make_unique<teledesk::PathManager>("TeleDesk");
  teledesk::InitLogger(path_manager->GetLogPath());

#ifdef _WIN32
#if TELEDESK_PORTABLE
  // The first configuration save runs before the GUI creates its cache.
  path_manager->CreateDirectories(path_manager->GetCachePath());
#endif
  teledesk::get_logger()->info(
      "TeleDesk executable: {}",
      std::filesystem::path(teledesk::platform::CurrentExecutablePath()).u8string());
#endif

  if (HasArgument(argc, argv, "--child")) {
    // Compatibility with a supervisor from an older, still-running build.
    teledesk::Render render;
    return render.Run(login_launch);
  }

#ifdef _WIN32
  TryStartManagedWindowsService();
#endif

  // Keep the startup configuration: loading it also repairs invalid settings.
  auto config = std::make_unique<teledesk::ConfigCenter>(
      path_manager->GetCachePath() / "config.ini");
  bool enable_daemon = config->IsEnableDaemon();
#if defined(__APPLE__) || (defined(__linux__) && !defined(__OHOS__))
  if (!config->MigrateAutostart()) {
    teledesk::get_logger()->warn(
        "Could not migrate the legacy autostart entry");
  }
#endif

#ifdef __linux__
  // The headless supervisor owns the display and application lifetime. A
  // detached daemon would outlive its display; systemd can restart the whole
  // session instead.
  if (std::getenv("TELEDESK_HEADLESS_ACTIVE") ||
      teledesk::HeadlessConsole::Instance().active()) enable_daemon = false;

  auto& runtime_daemon = teledesk::platform::LinuxRuntimeDaemon::Instance();
  runtime_daemon.Initialize(
      argc, argv, !std::getenv("TELEDESK_HEADLESS_ACTIVE") &&
                      !teledesk::HeadlessConsole::Instance().active());
#elif defined(_WIN32)
  auto& runtime_daemon = teledesk::platform::WindowsRuntimeDaemon::Instance();
  runtime_daemon.Initialize();
#elif defined(__APPLE__)
  auto& runtime_daemon = teledesk::platform::MacRuntimeDaemon::Instance();
  runtime_daemon.Initialize(argc, argv);
#endif
#if defined(__linux__) || defined(_WIN32) || defined(__APPLE__)
  std::string daemon_error;
  if (!runtime_daemon.SetEnabled(enable_daemon, daemon_error)) {
    teledesk::get_logger()->warn("Could not start daemon: {}", daemon_error);
  }
#endif
  teledesk::Render render(std::move(config));
  const int result = render.Run(login_launch);
#if defined(__linux__) || defined(_WIN32) || defined(__APPLE__)
  runtime_daemon.Shutdown(result != 0);
#endif
  return result;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
  if (argc > 1 && std::strcmp(argv[1], "--windows-privacy-display-guard") == 0) {
    teledesk::PathManager paths("TeleDesk");
    teledesk::InitLogger(paths.GetLogPath(), "teledesk-display-guard");
    return teledesk::RunWindowsPrivacyDisplayGuard(argc, argv);
  }
#endif
#ifdef __APPLE__
  if (argc == 2 && std::strcmp(argv[1], "--mac-privacy-display-guard") == 0) {
    teledesk::PathManager paths("TeleDesk");
    teledesk::InitLogger(paths.GetLogPath(), "teledesk-display-guard");
    return teledesk::RunMacPrivacyDisplayGuard();
  }
#endif
#if defined(__APPLE__) || (defined(__linux__) && !defined(__OHOS__))
  if (argc == 2 && std::strcmp(argv[1], "--autostart-migrate") == 0) {
    teledesk::PathManager paths("TeleDesk");
    const auto config = paths.GetCachePath() / "config.ini";
    std::error_code error;
    if (!std::filesystem::exists(config, error))
      return !error && teledesk::platform::MigrateLegacyAutostart("TeleDesk") ? 0 : 1;
    teledesk::platform::SingleInstanceGuard client;
    std::string reason;
    const auto acquired = client.TryAcquire(teledesk::platform::InstanceRole::kClient, reason);
    if (acquired == teledesk::platform::InstanceResult::kError) return 1;
    teledesk::InitLogger(paths.GetLogPath(), "teledesk-autostart-cli");
    return teledesk::ConfigCenter::MigrateAutostartFromFile(
        config.string(), acquired == teledesk::platform::InstanceResult::kAlreadyRunning) ? 0 : 1;
  }
#endif
#ifdef __APPLE__
  if (argc >= 2 &&
      std::strcmp(argv[1], teledesk::platform::kMacDaemonArgument) == 0) {
    return teledesk::platform::RunMacRuntimeDaemon(argc, argv);
  }
#endif
#ifdef _WIN32
  if (argc >= 2 &&
      std::strcmp(argv[1], teledesk::platform::kWindowsDaemonArgument) == 0) {
    return teledesk::platform::RunWindowsRuntimeDaemon();
  }
  // Apply in every GUI process, including legacy --child launches. The watcher
  // keeps the default shutdown priority so it ends before this remote host.
  const DWORD shutdown_error = teledesk::ConfigureWindowsShutdownOrder(
      teledesk::WindowsShutdownRole::host);
  if (shutdown_error != ERROR_SUCCESS) {
    std::cerr << "Could not configure Windows host shutdown order, error="
              << shutdown_error << '\n';
  }
#endif
#ifdef __linux__
  // Run before GUI, configuration, logging or display initialization.
  if (argc >= 2 &&
      std::strcmp(argv[1], teledesk::platform::kLinuxDaemonArgument) == 0) {
    return teledesk::platform::RunLinuxRuntimeDaemon(argc, argv);
  }
  if (argc == 2 &&
      std::strcmp(argv[1], teledesk::kLinuxPrivacyGuardArgument) == 0) {
    return teledesk::RunLinuxPrivacyGuard();
  }
  auto& console = teledesk::HeadlessConsole::Instance();
  if (argc == 2 && std::strcmp(argv[1], "--headless-help") == 0) {
    teledesk::PathManager paths("TeleDesk");
    CSimpleIniA config;
    config.SetUnicode(true);
    config.LoadFile((paths.GetCachePath() / "config.ini").string().c_str());
    const auto language = config.GetLongValue(
        "Settings", "language", teledesk::ConfigCenter::kSystemLanguageSetting);
    console.SetLanguage(static_cast<int>(teledesk::ConfigCenter::LanguageFromSetting(language)));
    std::cout << console.Text("console_cli_help");
    return 0;
  }
#endif
#ifdef _WIN32
  if (argc > 1 && std::strcmp(argv[1], "--unattended-host") == 0) {
    // Internal service entry point: never elevate an ordinary invocation into
    // a SYSTEM host, and never open the GUI or the per-user daemon here.
    if (argc != 4 || !teledesk::IsLocalSystemProcess() ||
        !teledesk::RepairUnattendedDirectory(false) ||
        (!teledesk::IsUnattendedEnabled() &&
         !teledesk::SharedHostIdentity::GuiPresent()))
      return 1;
    const std::string name(argv[2]);
    if (name.rfind("Global\\TeleDeskUnattendedStop-", 0) != 0) return 1;
    const std::wstring wide_name(name.begin(), name.end());
    HANDLE stop = OpenEventW(SYNCHRONIZE, FALSE, wide_name.c_str());
    if (!stop) return 1;
    const std::string lifetime_name(argv[3]);
    teledesk::ServiceLifetimeWatcher lifetime;
    if (!lifetime.Start(
            std::wstring(lifetime_name.begin(), lifetime_name.end()))) {
      CloseHandle(stop);
      return 1;
    }
    // Runtime members can log during construction. Select the protected host
    // log before constructing Render, not after its logger has already opened.
    const auto log_directory = teledesk::UnattendedLogPath();
    if (log_directory.empty()) {
      CloseHandle(stop);
      return 1;
    }
    teledesk::InitLogger(log_directory);
    teledesk::UnattendedPower power(wide_name);
    teledesk::Render render;
    const int result = render.RunUnattended(stop, power);
    CloseHandle(stop);
    return result;
  }
  // Installer maintenance must not start the GUI or the process supervisor.
  if (argc == 2 && (std::strcmp(argv[1], "--install-display-driver") == 0 ||
                    std::strcmp(argv[1], "--install-audio-driver") == 0)) {
    if (!teledesk::IsAdministratorProcess()) return ERROR_ELEVATION_REQUIRED;
    teledesk::PathManager paths("TeleDesk");
    teledesk::InitLogger(paths.GetLogPath(), "teledesk-driver-setup");
    if (std::strcmp(argv[1], "--install-audio-driver") == 0)
      return static_cast<int>(teledesk::InstallVbCableDriver());
    std::string error;
    const auto result = teledesk::InstallUsbmmiddDriver(teledesk::LocateUsbmmiddPackage(), &error);
    if (!error.empty()) teledesk::get_logger()->warn("Virtual display driver setup: {}", error);
    return static_cast<int>(result);
  }
  if (argc == 2 && (std::strcmp(argv[1], "--autostart-migrate") == 0 ||
                    std::strcmp(argv[1], "--autostart-uninstall") == 0)) {
    teledesk::PathManager paths("TeleDesk");
    teledesk::InitLogger(paths.GetLogPath(),
                          "teledesk-autostart-cli");
    std::string migration_error;
    const bool success =
        std::strcmp(argv[1], "--autostart-migrate") == 0
            ? teledesk::MigrateServiceAutostart(false, migration_error)
            : teledesk::platform::RemoveInstalledAutostart("TeleDesk");
    return success ? 0 : 1;
  }
  if (argc == 2 &&
      std::strcmp(argv[1], teledesk::kSlintRendererProbeArgument) == 0) {
    return teledesk::RunSlintRendererProbe();
  }
  if (argc > 1 && IsServiceCliCommand(argv[1])) {
    EnsureConsoleForCli();
    teledesk::platform::SingleInstanceGuard cli_instance;
    // Unattended changes acquire this lease in the shared GUI/CLI entry point.
    const bool unattended_change = std::strcmp(argv[1], "--unattended-enable") == 0 ||
        std::strcmp(argv[1], "--unattended-disable") == 0;
    if (!unattended_change &&
        AcquireInstance(cli_instance, teledesk::platform::InstanceRole::kServiceCli) !=
            teledesk::platform::InstanceResult::kAcquired) return 1;
    // The uninstaller removes the log directory, so never open a sink in it.
    if (std::strcmp(argv[1], "--purge-local-data") != 0) {
      teledesk::PathManager paths("TeleDesk");
      teledesk::InitLogger(paths.GetLogPath(), "teledesk-service-cli");
    }
    return HandleServiceCliCommand(argv[1]);
  }
#endif

  using teledesk::platform::InstanceResult;
#if TELEDESK_HAS_UPDATER
  // Installer CLI commands above stay available during maintenance. Ordinary
  // launches (including daemon restarts) must not reopen the installation.
  try {
    if (teledesk::updater::MaintenanceActive(teledesk::updater::ExecutablePath()))
      return 0;
  } catch (const std::exception& error) {
    std::cerr << "Cannot check update maintenance: " << error.what() << '\n';
    return 1;
  }
#endif
  using teledesk::platform::InstanceRole;
  teledesk::platform::SingleInstanceGuard launcher_instance;
  teledesk::platform::SingleInstanceGuard client_instance;
  const bool login_launch = HasArgument(argc, argv, "--autostart");
  const bool child = HasArgument(argc, argv, "--child");
  if (!child) {
    const auto result = AcquireInstance(launcher_instance, InstanceRole::kLauncher);
    if (result != InstanceResult::kAcquired)
      return ExitForExistingInstance(result, !login_launch);
  }
  const auto result = AcquireInstance(client_instance, InstanceRole::kClient);
  if (result != InstanceResult::kAcquired)
    return ExitForExistingInstance(result, !child && !login_launch);

#ifdef __linux__
  const int exit_code = teledesk::RunWithLinuxDisplay(
      argc, argv, [&] { return RunApplication(argc, argv, login_launch); }, [&] {
        teledesk::PathManager paths("TeleDesk");
        if (console.Enable(paths.GetLogPath(), paths.GetCachePath() / "config.ini")) return true;
        std::cerr << "无法初始化日志或控制台，启动失败。\n";
        return false;
      });
  if (console.active()) {
    console.Notify(exit_code == 0 ? console.Text("console_exited")
        : console.Text("console_stopped") + " " + std::to_string(exit_code) +
          "; " + console.Text("console_log_file") + ": " + console.diagnostic_path());
  }
  return exit_code;
#elif defined(_WIN32)
  try {
    return RunApplication(argc, argv, login_launch);
  } catch (const std::exception& error) {
    teledesk::platform::WindowsRuntimeDaemon::Instance().Shutdown(false);
    std::string message = "TeleDesk could not continue.\n\n";
    message += error.what();
    if (const auto* system = dynamic_cast<const std::system_error*>(&error)) {
      message += " (" + std::string(system->code().category().name()) + " " +
                 std::to_string(system->code().value()) + ")";
    }
    try {
      teledesk::get_logger()->error("{}", message);
    } catch (const std::exception&) {
      // The failure itself may have prevented the file logger from opening.
      std::cerr << message << '\n';
    }
    MessageBoxA(nullptr, message.c_str(), "TeleDesk", MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
    return 1;
  }
#else
  return RunApplication(argc, argv, login_launch);
#endif
}
