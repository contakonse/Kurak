#pragma once

#include "Common.h"
#include <memory>
#include <vector>
#include <functional>

namespace Kurak {

    class KURAK_API ProcessManager {
    public:
        ProcessManager();
        ~ProcessManager();

        // Process launching and management
        Result LaunchProcess(const LaunchConfig& config);
        Result TerminateProcess(DWORD processId);
        Result IsProcessRunning(DWORD processId);
        Result GetProcessInfo(DWORD processId, ProcessInfo& info);
        
        // Process enumeration
        Result GetRunningProcesses(std::vector<ProcessInfo>& processes);
        Result FindProcessByName(const String& processName, std::vector<ProcessInfo>& processes);
        Result FindProcessByPath(const String& executablePath, std::vector<ProcessInfo>& processes);
        
        // Process monitoring
        Result StartProcessMonitoring();
        Result StopProcessMonitoring();
        void SetProcessCallback(ProcessCallback callback);
        
        // Steam-specific process management
        Result LaunchSteam(const String& steamPath, const StringList& arguments);
        Result IsSteamRunning();
        Result GetSteamProcessInfo(SteamInfo& steamInfo);
        Result TerminateSteam();
        
        // Process injection and hooks (advanced features)
        Result InjectDLL(DWORD processId, const String& dllPath);
        Result SetProcessPriority(DWORD processId, DWORD priority);
        Result SetProcessAffinity(DWORD processId, DWORD_PTR affinityMask);

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl;
        
        // Internal helper methods
        Result CreateProcessInternal(const LaunchConfig& config, PROCESS_INFORMATION& pi);
        Result WaitForProcessExit(DWORD processId, DWORD timeoutMs);
        void ProcessMonitorThread();
        
        // Static callbacks for Windows API
        static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam);
        static DWORD WINAPI ProcessMonitorThreadProc(LPVOID lpParam);
    };

    // Factory function for creating ProcessManager instance
    KURAK_API std::unique_ptr<ProcessManager> CreateProcessManager();
}
