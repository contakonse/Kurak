#pragma once

#include "Common.h"
#include "ProcessManager.h"
#include <memory>

namespace Kurak {

    class KURAK_API SteamLauncher {
    public:
        SteamLauncher();
        ~SteamLauncher();

        // Steam detection and validation
        Result DetectSteamInstallation();
        Result ValidateSteamInstallation(const String& steamPath);
        Result GetSteamInfo(SteamInfo& steamInfo);
        
        // Steam launching with various configurations
        Result LaunchSteam(const StringList& arguments = {});
        Result LaunchSteamSilent();
        Result LaunchSteamWithGame(const String& gameId);
        Result LaunchSteamBigPicture();
        Result LaunchSteamVR();
        
        // Steam process management
        Result IsSteamRunning();
        Result TerminateSteam();
        Result RestartSteam();
        
        // Steam configuration and tweaks
        Result ApplySteamTweaks();
        Result SetSteamLaunchOptions(const String& appId, const String& launchOptions);
        Result GetSteamLaunchOptions(const String& appId, String& launchOptions);
        
        // Steam library management
        Result GetSteamLibraryPaths(std::vector<String>& libraryPaths);
        Result AddSteamLibrary(const String& libraryPath);
        Result RemoveSteamLibrary(const String& libraryPath);
        
        // Steam user management
        Result GetSteamUsers(std::vector<String>& users);
        Result SetSteamUser(const String& username);
        Result GetCurrentSteamUser(String& username);
        
        // Advanced features
        Result InjectSteamOverlay(DWORD processId);
        Result DisableSteamOverlay();
        Result EnableSteamOverlay();
        Result SetSteamBetaBranch(const String& branchName);
        
        // Callbacks for launch events
        void SetLaunchCallback(std::function<void(bool success, const String& message)> callback);
        void SetSteamStatusCallback(std::function<void(bool isRunning)> callback);

    private:
        std::unique_ptr<ProcessManager> m_processManager;
        SteamInfo m_steamInfo;
        bool m_steamDetected;
        
        // Callbacks
        std::function<void(bool, const String&)> m_launchCallback;
        std::function<void(bool)> m_steamStatusCallback;
        
        // Internal methods
        Result LoadSteamConfig();
        Result SaveSteamConfig();
        Result ParseSteamConfig();
        Result GetSteamRegistryInfo();
        Result ValidateSteamExecutable(const String& steamPath);
        Result GetSteamVersion(const String& steamPath, String& version);
        Result LaunchSteamInternal(const StringList& arguments, bool waitForExit = false);
        void NotifyLaunchCallback(bool success, const String& message);
        void NotifySteamStatusCallback(bool isRunning);
        
        // Steam-specific registry operations
        Result GetSteamRegistryPath(String& path);
        Result GetSteamRegistryValue(const String& valueName, String& value);
        Result SetSteamRegistryValue(const String& valueName, const String& value);
        
        // Steam config file operations
        Result ParseSteamConfigFile(const String& configPath);
        Result UpdateSteamConfigFile(const String& configPath, const StringMap& settings);
    };

    // Factory function
    KURAK_API std::unique_ptr<SteamLauncher> CreateSteamLauncher();
}
