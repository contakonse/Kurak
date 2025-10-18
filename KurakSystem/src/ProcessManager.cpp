#include "ProcessManager.h"
#include <tlhelp32.h>
#include <psapi.h>
#include <thread>
#include <atomic>

namespace Kurak {

    class ProcessManager::Impl {
    public:
        std::atomic<bool> m_monitoringActive{false};
        HANDLE m_monitorThread{nullptr};
        ProcessCallback m_processCallback;
        std::vector<DWORD> m_knownProcesses;
        CRITICAL_SECTION m_criticalSection;
        
        Impl() {
            InitializeCriticalSection(&m_criticalSection);
        }
        
        ~Impl() {
            StopMonitoring();
            DeleteCriticalSection(&m_criticalSection);
        }
        
        void StartMonitoring() {
            if (!m_monitoringActive.exchange(true)) {
                m_monitorThread = CreateThread(nullptr, 0, ProcessMonitorThreadProc, this, 0, nullptr);
            }
        }
        
        void StopMonitoring() {
            if (m_monitoringActive.exchange(false)) {
                if (m_monitorThread) {
                    WaitForSingleObject(m_monitorThread, 5000);
                    CloseHandle(m_monitorThread);
                    m_monitorThread = nullptr;
                }
            }
        }
        
        static DWORD WINAPI ProcessMonitorThreadProc(LPVOID lpParam) {
            auto* impl = static_cast<Impl*>(lpParam);
            impl->MonitorLoop();
            return 0;
        }
        
        void MonitorLoop() {
            while (m_monitoringActive.load()) {
                std::vector<DWORD> currentProcesses;
                GetCurrentProcessList(currentProcesses);
                
                // Check for new processes
                EnterCriticalSection(&m_criticalSection);
                for (DWORD pid : currentProcesses) {
                    if (std::find(m_knownProcesses.begin(), m_knownProcesses.end(), pid) == m_knownProcesses.end()) {
                        ProcessInfo info;
                        if (GetProcessInfoInternal(pid, info).IsSuccess() && m_processCallback) {
                            m_processCallback(info);
                        }
                    }
                }
                m_knownProcesses = std::move(currentProcesses);
                LeaveCriticalSection(&m_criticalSection);
                
                Sleep(1000); // Check every second
            }
        }
        
        void GetCurrentProcessList(std::vector<DWORD>& processes) {
            HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (snapshot == INVALID_HANDLE_VALUE) return;
            
            PROCESSENTRY32W pe32;
            pe32.dwSize = sizeof(PROCESSENTRY32W);
            
            if (Process32FirstW(snapshot, &pe32)) {
                do {
                    processes.push_back(pe32.th32ProcessID);
                } while (Process32NextW(snapshot, &pe32));
            }
            
            CloseHandle(snapshot);
        }
        
        Result GetProcessInfoInternal(DWORD processId, ProcessInfo& info) {
            HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
            if (!hProcess) {
                return Result(ResultCode::ProcessNotFound, L"Failed to open process");
            }
            
            // Get process name
            WCHAR processName[MAX_PATH];
            DWORD size = MAX_PATH;
            if (QueryFullProcessImageNameW(hProcess, 0, processName, &size)) {
                info.processName = processName;
            }
            
            // Get executable path
            info.executablePath = processName;
            
            // Get process ID
            info.processId = processId;
            
            // Get start time
            FILETIME creationTime, exitTime, kernelTime, userTime;
            if (GetProcessTimes(hProcess, &creationTime, &exitTime, &kernelTime, &userTime)) {
                ULARGE_INTEGER ul;
                ul.LowPart = creationTime.dwLowDateTime;
                ul.HighPart = creationTime.dwHighDateTime;
                info.startTime = std::chrono::system_clock::from_time_t(
                    (ul.QuadPart - 116444736000000000ULL) / 10000000ULL
                );
            }
            
            CloseHandle(hProcess);
            return Result();
        }
    };

    ProcessManager::ProcessManager() : m_impl(std::make_unique<Impl>()) {}

    ProcessManager::~ProcessManager() = default;

    Result ProcessManager::LaunchProcess(const LaunchConfig& config) {
        KURAK_LOG_INFO("ProcessManager", Utils::FormatString(L"Launching process: %s", config.executablePath.c_str()).c_str());
        
        PROCESS_INFORMATION pi = {};
        STARTUPINFOW si = {};
        si.cb = sizeof(STARTUPINFOW);
        
        if (config.createNewConsole) {
            si.dwFlags |= STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_SHOW;
            KURAK_LOG_DEBUG("ProcessManager", "Creating new console window");
        }
        
        // Build command line
        String commandLine = L"\"" + config.executablePath + L"\"";
        for (const auto& arg : config.arguments) {
            commandLine += L" " + arg;
        }
        
        KURAK_LOG_DEBUG("ProcessManager", Utils::FormatString(L"Command line: %s", commandLine.c_str()).c_str());
        
        // Set up environment variables
        StringMap envVars = config.environmentVariables;
        String envBlock;
        if (!envVars.empty()) {
            KURAK_LOG_DEBUG("ProcessManager", Utils::FormatString(L"Setting %d environment variables", envVars.size()).c_str());
            for (const auto& [key, value] : envVars) {
                envBlock += key + L"=" + value + L"\0";
                KURAK_LOG_DEBUG("ProcessManager", Utils::FormatString(L"Environment: %s=%s", key.c_str(), value.c_str()).c_str());
            }
            envBlock += L"\0";
        }
        
        // Create process
        BOOL success = CreateProcessW(
            config.executablePath.c_str(),
            const_cast<LPWSTR>(commandLine.c_str()),
            nullptr,
            nullptr,
            FALSE,
            config.createNewConsole ? CREATE_NEW_CONSOLE : 0,
            envBlock.empty() ? nullptr : const_cast<LPVOID>(static_cast<LPCVOID>(envBlock.c_str())),
            config.workingDirectory.empty() ? nullptr : config.workingDirectory.c_str(),
            &si,
            &pi
        );
        
        if (!success) {
            String errorMsg = Utils::GetLastErrorString();
            KURAK_LOG_ERROR("ProcessManager", Utils::FormatString(L"Failed to create process: %s", errorMsg.c_str()).c_str());
            return Result(ResultCode::Error, errorMsg);
        }
        
        KURAK_LOG_INFO("ProcessManager", Utils::FormatString(L"Process created successfully with PID: %d", pi.dwProcessId).c_str());
        
        // Set process priority if specified
        if (config.priority != NORMAL_PRIORITY_CLASS) {
            if (SetPriorityClass(pi.hProcess, config.priority)) {
                KURAK_LOG_DEBUG("ProcessManager", Utils::FormatString(L"Set process priority to: %d", config.priority).c_str());
            } else {
                KURAK_LOG_WARNING("ProcessManager", "Failed to set process priority");
            }
        }
        
        if (config.waitForExit) {
            KURAK_LOG_DEBUG("ProcessManager", Utils::FormatString(L"Waiting for process exit (timeout: %d ms)", config.timeoutMs).c_str());
            DWORD waitResult = WaitForSingleObject(pi.hProcess, config.timeoutMs);
            if (waitResult == WAIT_TIMEOUT) {
                KURAK_LOG_WARNING("ProcessManager", "Process wait timed out");
            } else {
                KURAK_LOG_DEBUG("ProcessManager", "Process wait completed");
            }
        }
        
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        
        KURAK_LOG_INFO("ProcessManager", "Process launch completed successfully");
        return Result();
    }

    Result ProcessManager::TerminateProcess(DWORD processId) {
        HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, processId);
        if (!hProcess) {
            return Result(ResultCode::ProcessNotFound, L"Failed to open process for termination");
        }
        
        BOOL success = TerminateProcess(hProcess, 0);
        CloseHandle(hProcess);
        
        if (!success) {
            return Result(ResultCode::Error, Utils::GetLastErrorString());
        }
        
        return Result();
    }

    Result ProcessManager::IsProcessRunning(DWORD processId) {
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, processId);
        if (!hProcess) {
            return Result(ResultCode::ProcessNotFound);
        }
        
        DWORD exitCode;
        BOOL success = GetExitCodeProcess(hProcess, &exitCode);
        CloseHandle(hProcess);
        
        if (!success) {
            return Result(ResultCode::Error, Utils::GetLastErrorString());
        }
        
        if (exitCode != STILL_ACTIVE) {
            return Result(ResultCode::NotFound, L"Process is not running");
        }
        
        return Result();
    }

    Result ProcessManager::GetProcessInfo(DWORD processId, ProcessInfo& info) {
        return m_impl->GetProcessInfoInternal(processId, info);
    }

    Result ProcessManager::GetRunningProcesses(std::vector<ProcessInfo>& processes) {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) {
            return Result(ResultCode::Error, Utils::GetLastErrorString());
        }
        
        PROCESSENTRY32W pe32;
        pe32.dwSize = sizeof(PROCESSENTRY32W);
        
        if (Process32FirstW(snapshot, &pe32)) {
            do {
                ProcessInfo info;
                if (GetProcessInfo(pe32.th32ProcessID, info).IsSuccess()) {
                    processes.push_back(info);
                }
            } while (Process32NextW(snapshot, &pe32));
        }
        
        CloseHandle(snapshot);
        return Result();
    }

    Result ProcessManager::FindProcessByName(const String& processName, std::vector<ProcessInfo>& processes) {
        std::vector<ProcessInfo> allProcesses;
        Result result = GetRunningProcesses(allProcesses);
        if (!result.IsSuccess()) {
            return result;
        }
        
        for (const auto& process : allProcesses) {
            if (process.processName.find(processName) != String::npos) {
                processes.push_back(process);
            }
        }
        
        return Result();
    }

    Result ProcessManager::LaunchSteam(const String& steamPath, const StringList& arguments) {
        LaunchConfig config;
        config.executablePath = steamPath;
        config.arguments = arguments;
        config.waitForExit = false;
        config.createNewConsole = false;
        config.priority = NORMAL_PRIORITY_CLASS;
        
        return LaunchProcess(config);
    }

    Result ProcessManager::IsSteamRunning() {
        std::vector<ProcessInfo> steamProcesses;
        Result result = FindProcessByName(L"steam.exe", steamProcesses);
        if (!result.IsSuccess()) {
            return result;
        }
        
        return steamProcesses.empty() ? 
            Result(ResultCode::NotFound, L"Steam is not running") : 
            Result();
    }

    Result ProcessManager::StartProcessMonitoring() {
        m_impl->StartMonitoring();
        return Result();
    }

    Result ProcessManager::StopProcessMonitoring() {
        m_impl->StopMonitoring();
        return Result();
    }

    void ProcessManager::SetProcessCallback(ProcessCallback callback) {
        m_impl->m_processCallback = callback;
    }

    std::unique_ptr<ProcessManager> CreateProcessManager() {
        return std::make_unique<ProcessManager>();
    }
}
