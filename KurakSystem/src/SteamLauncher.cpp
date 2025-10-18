#include "SteamLauncher.h"
#include "RegistryManager.h"
#include <shlobj.h>
#include <fstream>
#include <sstream>

namespace Kurak {

    SteamLauncher::SteamLauncher() 
        : m_processManager(CreateProcessManager())
        , m_steamDetected(false)
    {
        KURAK_LOG_INFO("SteamLauncher", "Initializing Steam launcher");
        
        // Initialize Steam info
        m_steamInfo = {};
        m_steamInfo.isRunning = false;
        m_steamInfo.processId = 0;
        
        // Try to detect Steam installation on construction
        Result detectResult = DetectSteamInstallation();
        if (detectResult.IsSuccess()) {
            KURAK_LOG_INFO("SteamLauncher", "Steam installation detected during initialization");
        } else {
            KURAK_LOG_WARNING("SteamLauncher", Utils::FormatString(L"Steam detection failed: %s", detectResult.message.c_str()).c_str());
        }
    }

    SteamLauncher::~SteamLauncher() = default;

    Result SteamLauncher::DetectSteamInstallation() {
        RegistryManager registry;
        
        // Try HKEY_LOCAL_MACHINE first
        String steamPath;
        Result result = registry.GetStringValue(
            HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\WOW6432Node\\Valve\\Steam",
            L"InstallPath",
            steamPath
        );
        
        if (!result.IsSuccess()) {
            // Try HKEY_CURRENT_USER
            result = registry.GetStringValue(
                HKEY_CURRENT_USER,
                L"SOFTWARE\\Valve\\Steam",
                L"SteamPath",
                steamPath
            );
        }
        
        if (result.IsSuccess() && !steamPath.empty()) {
            // Convert forward slashes to backslashes if needed
            std::replace(steamPath.begin(), steamPath.end(), L'/', L'\\');
            
            // Validate the Steam installation
            result = ValidateSteamInstallation(steamPath);
            if (result.IsSuccess()) {
                m_steamInfo.installPath = steamPath;
                m_steamInfo.executablePath = steamPath + L"\\steam.exe";
                m_steamDetected = true;
                
                // Load additional Steam information
                LoadSteamConfig();
                GetSteamRegistryInfo();
                
                return Result();
            }
        }
        
        return Result(ResultCode::NotFound, L"Steam installation not found");
    }

    Result SteamLauncher::ValidateSteamInstallation(const String& steamPath) {
        String steamExe = steamPath + L"\\steam.exe";
        
        if (!Utils::FileExists(steamExe)) {
            return Result(ResultCode::NotFound, L"Steam executable not found");
        }
        
        // Check for other essential Steam files
        StringList essentialFiles = {
            L"steamapps",
            L"userdata",
            L"config"
        };
        
        for (const auto& file : essentialFiles) {
            String fullPath = steamPath + L"\\" + file;
            if (!Utils::DirectoryExists(fullPath) && !Utils::FileExists(fullPath)) {
                return Result(ResultCode::Error, L"Invalid Steam installation - missing: " + file);
            }
        }
        
        return Result();
    }

    Result SteamLauncher::LaunchSteam(const StringList& arguments) {
        KURAK_LOG_INFO("SteamLauncher", "Starting Steam launch process");
        
        if (!m_steamDetected) {
            String errorMsg = L"Steam not detected";
            KURAK_LOG_ERROR("SteamLauncher", Utils::FormatString(L"Launch failed: %s", errorMsg.c_str()).c_str());
            return Result(ResultCode::Error, errorMsg);
        }
        
        // Check if Steam is already running
        Result runningResult = IsSteamRunning();
        if (runningResult.IsSuccess()) {
            String errorMsg = L"Steam is already running";
            KURAK_LOG_WARNING("SteamLauncher", "Launch cancelled: Steam is already running");
            NotifyLaunchCallback(false, errorMsg);
            return Result(ResultCode::Error, errorMsg);
        }
        
        KURAK_LOG_DEBUG("SteamLauncher", Utils::FormatString(L"Launching Steam with %d arguments", arguments.size()).c_str());
        for (size_t i = 0; i < arguments.size(); ++i) {
            KURAK_LOG_DEBUG("SteamLauncher", Utils::FormatString(L"Argument %d: %s", i, arguments[i].c_str()).c_str());
        }
        
        // Apply pre-launch tweaks
        Result tweakResult = ApplySteamTweaks();
        if (!tweakResult.IsSuccess()) {
            // Log warning but continue
            // Logger::Warning(L"Failed to apply Steam tweaks: " + tweakResult.message);
        }
        
        // Launch Steam
        Result launchResult = LaunchSteamInternal(arguments, false);
        
        if (launchResult.IsSuccess()) {
            // Monitor Steam startup
            std::thread([this]() {
                Sleep(2000); // Wait a bit for Steam to start
                Result statusResult = IsSteamRunning();
                NotifySteamStatusCallback(statusResult.IsSuccess());
            }).detach();
        }
        
        NotifyLaunchCallback(launchResult.IsSuccess(), launchResult.message);
        return launchResult;
    }

    Result SteamLauncher::LaunchSteamSilent() {
        StringList silentArgs = {
            L"-silent",
            L"-no-cef-sandbox",
            L"-disable-gpu-sandbox"
        };
        return LaunchSteam(silentArgs);
    }

    Result SteamLauncher::LaunchSteamBigPicture() {
        StringList bpArgs = {
            L"-silent",
            L"-bigpicture"
        };
        return LaunchSteam(bpArgs);
    }

    Result SteamLauncher::LaunchSteamVR() {
        StringList vrArgs = {
            L"-silent",
            L"-vr"
        };
        return LaunchSteam(vrArgs);
    }

    Result SteamLauncher::IsSteamRunning() {
        std::vector<ProcessInfo> steamProcesses;
        Result result = m_processManager->FindProcessByName(L"steam.exe", steamProcesses);
        
        if (result.IsSuccess() && !steamProcesses.empty()) {
            m_steamInfo.isRunning = true;
            m_steamInfo.processId = steamProcesses[0].processId;
            return Result();
        }
        
        m_steamInfo.isRunning = false;
        m_steamInfo.processId = 0;
        return Result(ResultCode::NotFound, L"Steam is not running");
    }

    Result SteamLauncher::TerminateSteam() {
        Result runningResult = IsSteamRunning();
        if (!runningResult.IsSuccess()) {
            return Result(ResultCode::NotFound, L"Steam is not running");
        }
        
        Result result = m_processManager->TerminateProcess(m_steamInfo.processId);
        if (result.IsSuccess()) {
            m_steamInfo.isRunning = false;
            m_steamInfo.processId = 0;
            NotifySteamStatusCallback(false);
        }
        
        return result;
    }

    Result SteamLauncher::RestartSteam() {
        // Terminate Steam if running
        if (IsSteamRunning().IsSuccess()) {
            Result terminateResult = TerminateSteam();
            if (!terminateResult.IsSuccess()) {
                return terminateResult;
            }
            
            // Wait for Steam to fully terminate
            Sleep(3000);
        }
        
        // Launch Steam
        return LaunchSteam();
    }

    Result SteamLauncher::ApplySteamTweaks() {
        // Apply environment variables
        StringMap envVars;
        envVars[L"STEAM_COMPAT_USE_WINED3D"] = L"1";
        envVars[L"STEAM_COMPAT_FORCE_32BIT"] = L"0";
        
        for (const auto& [key, value] : envVars) {
            SetEnvironmentVariableW(key.c_str(), value.c_str());
        }
        
        return Result();
    }

    Result SteamLauncher::GetSteamInfo(SteamInfo& steamInfo) {
        if (!m_steamDetected) {
            return Result(ResultCode::Error, L"Steam not detected");
        }
        
        // Update running status
        IsSteamRunning();
        
        steamInfo = m_steamInfo;
        return Result();
    }

    Result SteamLauncher::LaunchSteamInternal(const StringList& arguments, bool waitForExit) {
        LaunchConfig config;
        config.executablePath = m_steamInfo.executablePath;
        config.arguments = arguments;
        config.waitForExit = waitForExit;
        config.createNewConsole = false;
        config.priority = NORMAL_PRIORITY_CLASS;
        
        return m_processManager->LaunchProcess(config);
    }

    void SteamLauncher::SetLaunchCallback(std::function<void(bool, const String&)> callback) {
        m_launchCallback = callback;
    }

    void SteamLauncher::SetSteamStatusCallback(std::function<void(bool)> callback) {
        m_steamStatusCallback = callback;
    }

    void SteamLauncher::NotifyLaunchCallback(bool success, const String& message) {
        if (m_launchCallback) {
            m_launchCallback(success, message);
        }
    }

    void SteamLauncher::NotifySteamStatusCallback(bool isRunning) {
        if (m_steamStatusCallback) {
            m_steamStatusCallback(isRunning);
        }
    }

    Result SteamLauncher::LoadSteamConfig() {
        if (!m_steamDetected) {
            return Result(ResultCode::Error, L"Steam not detected");
        }
        
        String configPath = m_steamInfo.installPath + L"\\config\\config.vdf";
        m_steamInfo.configPath = configPath;
        
        // Parse Steam config file
        return ParseSteamConfigFile(configPath);
    }

    Result SteamLauncher::ParseSteamConfigFile(const String& configPath) {
        if (!Utils::FileExists(configPath)) {
            return Result(ResultCode::NotFound, L"Steam config file not found");
        }
        
        // This is a simplified parser - in a real implementation,
        // you'd want a proper VDF (Valve Data Format) parser
        std::wifstream file(configPath);
        if (!file.is_open()) {
            return Result(ResultCode::Error, L"Failed to open Steam config file");
        }
        
        String line;
        while (std::getline(file, line)) {
            // Look for user data path
            if (line.find(L"BaseInstallFolder_") != String::npos) {
                // Extract library path
                size_t start = line.find(L"\t\t\"") + 3;
                size_t end = line.find(L"\"", start);
                if (start != String::npos && end != String::npos) {
                    String libraryPath = line.substr(start, end - start);
                    // Store library path (implementation would depend on your data structure)
                }
            }
        }
        
        return Result();
    }

    Result SteamLauncher::GetSteamRegistryInfo() {
        RegistryManager registry;
        
        // Get Steam user data path
        String userDataPath;
        Result result = registry.GetStringValue(
            HKEY_CURRENT_USER,
            L"SOFTWARE\\Valve\\Steam",
            L"SteamPath",
            userDataPath
        );
        
        if (result.IsSuccess()) {
            m_steamInfo.userDataPath = userDataPath + L"\\userdata";
        }
        
        return Result();
    }

    std::unique_ptr<SteamLauncher> CreateSteamLauncher() {
        return std::make_unique<SteamLauncher>();
    }
}
