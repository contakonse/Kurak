#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

#ifdef KURAK_SYSTEM_EXPORTS
#define KURAK_API __declspec(dllexport)
#else
#define KURAK_API __declspec(dllimport)
#endif

// Common types and utilities
namespace Kurak {

    using String = std::wstring;
    using StringList = std::vector<std::wstring>;
    using StringMap = std::map<std::wstring, std::wstring>;
    
    // Result type for operations
    enum class ResultCode {
        Success = 0,
        Error = 1,
        NotFound = 2,
        AccessDenied = 3,
        InvalidParameter = 4,
        ProcessNotFound = 5,
        RegistryError = 6,
        EnvironmentError = 7
    };

    struct Result {
        ResultCode code;
        std::wstring message;
        
        Result(ResultCode c = ResultCode::Success, const std::wstring& msg = L"") 
            : code(c), message(msg) {}
        
        bool IsSuccess() const { return code == ResultCode::Success; }
    };

    // Process information structure
    struct ProcessInfo {
        DWORD processId;
        String processName;
        String executablePath;
        String commandLine;
        DWORD parentProcessId;
        std::chrono::system_clock::time_point startTime;
    };

    // Steam-specific structures
    struct SteamInfo {
        String installPath;
        String executablePath;
        String userDataPath;
        String configPath;
        bool isRunning;
        DWORD processId;
        String version;
    };

    // Launch configuration
    struct LaunchConfig {
        String executablePath;
        StringList arguments;
        StringMap environmentVariables;
        String workingDirectory;
        bool waitForExit;
        DWORD timeoutMs;
        DWORD priority;
        bool createNewConsole;
    };

    // Callback types
    using ProcessCallback = std::function<void(const ProcessInfo&)>;
    using LogCallback = std::function<void(const std::wstring&)>;
    using ProgressCallback = std::function<void(int)>;

    // Utility functions
    namespace Utils {
        KURAK_API String WidenString(const std::string& str);
        KURAK_API std::string NarrowString(const String& str);
        KURAK_API String GetLastErrorString();
        KURAK_API String FormatString(const wchar_t* format, ...);
        KURAK_API bool FileExists(const String& path);
        KURAK_API bool DirectoryExists(const String& path);
        KURAK_API String GetCurrentDirectory();
        KURAK_API String GetExecutablePath();
        KURAK_API String GetTempDirectory();
        KURAK_API void Sleep(DWORD milliseconds);
    }
}
