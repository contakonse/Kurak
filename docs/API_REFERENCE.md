# Kurak API Reference

## Overview

This document provides comprehensive API reference for all Kurak modules, including FFI interfaces, configuration schemas, and integration points.

## Rust Backend API

### Core Types

#### KurakConfig
```rust
pub struct KurakConfig {
    pub steam_path: Option<String>,
    pub launch_args: Vec<String>,
    pub pre_launch_scripts: Vec<String>,
    pub environment_vars: HashMap<String, String>,
    pub theme: String,
    pub auto_update: bool,
    pub log_level: String,
    pub steam_executable: String,
}
```

#### LaunchSession
```rust
pub struct LaunchSession {
    pub id: String,
    pub timestamp: DateTime<Utc>,
    pub steam_path: String,
    pub launch_args: Vec<String>,
    pub success: bool,
    pub error_message: Option<String>,
    pub duration_ms: u64,
}
```

#### LaunchHistory
```rust
pub struct LaunchHistory {
    pub sessions: Vec<LaunchSession>,
    pub total_launches: u32,
    pub successful_launches: u32,
    pub last_launch: Option<DateTime<Utc>>,
}
```

### Main Service

#### KurakBackend
```rust
impl KurakBackend {
    pub async fn new() -> Result<Self>;
    pub async fn detect_steam_path(&self) -> Result<Option<String>>;
    pub async fn load_config(&self) -> Result<()>;
    pub async fn save_config(&self) -> Result<()>;
    pub async fn get_config(&self) -> KurakConfig;
    pub async fn update_config<F>(&self, update_fn: F) -> Result<()>;
    pub async fn record_launch(&self, session: LaunchSession) -> Result<()>;
    pub async fn get_history(&self) -> LaunchHistory;
    pub async fn check_for_updates(&self) -> Result<Option<String>>;
    pub async fn validate_steam_installation(&self, path: &str) -> bool;
}
```

### FFI Interface

#### C Interop Functions
```rust
// Initialize backend
#[no_mangle]
pub extern "C" fn kurak_backend_init() -> i32;

// Get Steam path
#[no_mangle]
pub extern "C" fn kurak_get_steam_path() -> *mut c_char;

// Free string memory
#[no_mangle]
pub extern "C" fn kurak_free_string(s: *mut c_char);
```

## C++ System Module API

### Core Types

#### Result
```cpp
struct Result {
    ResultCode code;
    std::wstring message;
    
    Result(ResultCode c = ResultCode::Success, const std::wstring& msg = L"");
    bool IsSuccess() const;
};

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
```

#### ProcessInfo
```cpp
struct ProcessInfo {
    DWORD processId;
    String processName;
    String executablePath;
    String commandLine;
    DWORD parentProcessId;
    std::chrono::system_clock::time_point startTime;
};
```

#### SteamInfo
```cpp
struct SteamInfo {
    String installPath;
    String executablePath;
    String userDataPath;
    String configPath;
    bool isRunning;
    DWORD processId;
    String version;
};
```

#### LaunchConfig
```cpp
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
```

### Process Management

#### ProcessManager
```cpp
class ProcessManager {
public:
    ProcessManager();
    ~ProcessManager();

    // Process operations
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
    
    // Steam-specific operations
    Result LaunchSteam(const String& steamPath, const StringList& arguments);
    Result IsSteamRunning();
    Result GetSteamProcessInfo(SteamInfo& steamInfo);
    Result TerminateSteam();
    
    // Advanced features
    Result InjectDLL(DWORD processId, const String& dllPath);
    Result SetProcessPriority(DWORD processId, DWORD priority);
    Result SetProcessAffinity(DWORD processId, DWORD_PTR affinityMask);
};
```

### Steam Integration

#### SteamLauncher
```cpp
class SteamLauncher {
public:
    SteamLauncher();
    ~SteamLauncher();

    // Steam detection
    Result DetectSteamInstallation();
    Result ValidateSteamInstallation(const String& steamPath);
    Result GetSteamInfo(SteamInfo& steamInfo);
    
    // Steam launching
    Result LaunchSteam(const StringList& arguments = {});
    Result LaunchSteamSilent();
    Result LaunchSteamWithGame(const String& gameId);
    Result LaunchSteamBigPicture();
    Result LaunchSteamVR();
    
    // Process management
    Result IsSteamRunning();
    Result TerminateSteam();
    Result RestartSteam();
    
    // Configuration and tweaks
    Result ApplySteamTweaks();
    Result SetSteamLaunchOptions(const String& appId, const String& launchOptions);
    Result GetSteamLaunchOptions(const String& appId, String& launchOptions);
    
    // Library management
    Result GetSteamLibraryPaths(std::vector<String>& libraryPaths);
    Result AddSteamLibrary(const String& libraryPath);
    Result RemoveSteamLibrary(const String& libraryPath);
    
    // User management
    Result GetSteamUsers(std::vector<String>& users);
    Result SetSteamUser(const String& username);
    Result GetCurrentSteamUser(String& username);
    
    // Advanced features
    Result InjectSteamOverlay(DWORD processId);
    Result DisableSteamOverlay();
    Result EnableSteamOverlay();
    Result SetSteamBetaBranch(const String& branchName);
    
    // Callbacks
    void SetLaunchCallback(std::function<void(bool success, const String& message)> callback);
    void SetSteamStatusCallback(std::function<void(bool isRunning)> callback);
};
```

### Registry Management

#### RegistryManager
```cpp
class RegistryManager {
public:
    RegistryManager();
    ~RegistryManager();

    // String operations
    Result GetStringValue(HKEY hKey, const String& subKey, const String& valueName, String& value);
    Result SetStringValue(HKEY hKey, const String& subKey, const String& valueName, const String& value);
    Result DeleteStringValue(HKEY hKey, const String& subKey, const String& valueName);
    
    // DWORD operations
    Result GetDwordValue(HKEY hKey, const String& subKey, const String& valueName, DWORD& value);
    Result SetDwordValue(HKEY hKey, const String& subKey, const String& valueName, DWORD value);
    Result DeleteDwordValue(HKEY hKey, const String& subKey, const String& valueName);
    
    // Binary operations
    Result GetBinaryValueKV(hKey, const String& subKey, const String& valueName, std::vector<BYTE>& value);
    Result SetBinaryValue(HKEY hKey, const String& subKey, const String& valueName, const std::vector<BYTE>& value);
    Result DeleteBinaryValue(HKEY hKey, const String& subKey, const String& valueName);
    
    // Key operations
    Result CreateKey(HKEY hKey, const String& subKey);
    Result DeleteKey(HKEY hKey, const String& subKey);
    Result KeyExists(HKEY hKey, const String& subKey);
    Result ValueExists(HKEY hKey, const String& subKey, const String& valueName);
    
    // Enumeration
    Result EnumerateKeys(HKEY hKey, const String& subKey, std::vector<String>& keyNames);
    Result EnumerateValues(HKEY hKey, const String& subKey, std::vector<String>& valueNames);
    
    // Steam-specific operations
    Result GetSteamInstallPath(String& installPath);
    Result GetSteamUserDataPath(String& userDataPath);
    Result GetSteamLibraryPaths(std::vector<String>& libraryPaths);
    Result SetSteamLibraryPath(const String& libraryPath);
    
    // Helper methods
    Result BackupKey(HKEY hKey, const String& subKey, const String& backupPath);
    Result RestoreKey(HKEY hKey, const String& subKey, const String& backupPath);
};
```

### Logging

#### Logger
```cpp
enum class LogLevel {
    Trace = 0,
    Debug = 1,
    Info = 2,
    Warning = 3,
    Error = 4,
    Fatal = 5
};

class Logger {
public:
    static Logger& GetInstance();
    
    // Configuration
    void SetLevel(LogLevel level);
    void SetConsoleOutput(bool enabled);
    
    // Logging methods
    void Trace(const std::string& component, const std::string& message);
    void Debug(const std::string& component, const std::string& message);
    void Info(const std::string& component, const std::string& message);
    void Warning(const std::string& component, const std::string& message);
    void Error(const std::string& component, const std::string& message);
    void Fatal(const std::string& component, const std::string& message);
    
    // Generic logging
    void Log(LogLevel level, const std::string& component, const std::string& message);
};
```

## C# GUI API

### Application Structure

#### App.xaml.cs
```csharp
public partial class App : Application
{
    protected override async void OnStartup(StartupEventArgs e);
    private void InitializeLogging();
    private async Task InitializeBackendServices();
    protected override void OnExit(ExitEventArgs e);
}
```

#### MainWindow.xaml.cs
```csharp
public partial class MainWindow : Window
{
    // Initialization
    private void InitializeData();
    private void InitializeUI();
    private async Task InitializeAsync();
    
    // Steam operations
    private async void LaunchSteamButton_Click(object sender, RoutedEventArgs e);
    private async void LaunchSteamSilentButton_Click(object sender, RoutedEventArgs e);
    private async void LaunchBigPictureButton_Click(object sender, RoutedEventArgs e);
    private async void TerminateSteamButton_Click(object sender, RoutedEventArgs e);
    
    // Configuration
    private void SaveConfigurationButton_Click(object sender, RoutedEventArgs e);
    private void ResetConfigurationButton_Click(object sender, RoutedEventArgs e);
    
    // UI management
    private void UpdateSteamStatus(bool isRunning);
    private void UpdateStatus(string message, PackIconKind iconKind);
    private void UpdateStatistics();
    
    // Steam launching
    private async Task LaunchSteam(string[] arguments);
    private async Task<bool> CheckSteamStatus();
    private async Task LoadLaunchHistory();
    private async Task MonitorSteamStatus();
}
```

### View Models

#### LaunchSessionViewModel
```csharp
public class LaunchSessionViewModel
{
    public DateTime Timestamp { get; set; }
    public bool Success { get; set; }
    public string Arguments { get; set; }
    public long DurationMs { get; set; }
    public string ErrorMessage { get; set; }
}
```

#### EnvironmentVariableViewModel
```csharp
public class EnvironmentVariableViewModel
{
    public string Key { get; set; }
    public string Value { get; set; }
    
    public EnvironmentVariableViewModel();
    public EnvironmentVariableViewModel(string key, string value);
}
```

## Configuration Schema

### Main Configuration (config.json)

```json
{
  "version": "1.0.0",
  "steam": {
    "install_path": "string | null",
    "executable_name": "string",
    "auto_detect": "boolean",
    "auto_launch": "boolean",
    "default_launch_args": ["string"]
  },
  "launch": {
    "wait_for_exit": "boolean",
    "create_new_console": "boolean",
    "timeout_ms": "number",
    "priority": "string"
  },
  "environment": {
    "variables": {
      "string": "string"
    }
  },
  "gui": {
    "theme": "string",
    "primary_color": "string",
    "secondary_color": "string",
    "window_state": {
      "width": "number",
      "height": "number",
      "position": {
        "x": "number",
        "y": "number"
      },
      "maximized": "boolean"
    },
    "start_minimized": "boolean",
    "minimize_to_tray": "boolean",
    "show_splash": "boolean",
    "splash_duration_ms": "number"
  },
  "logging": {
    "level": "string",
    "file_rotation": {
      "enabled": "boolean",
      "max_files": "number",
      "max_size_mb": "number"
    },
    "console_output": "boolean",
    "file_output": "boolean",
    "log_directory": "string"
  },
  "features": {
    "process_monitoring": {
      "enabled": "boolean",
      "interval_ms": "number",
      "track_steam_only": "boolean"
    },
    "auto_update": {
      "enabled": "boolean",
      "check_interval_hours": "number",
      "update_channel": "string"
    },
    "backup": {
      "auto_backup": "boolean",
      "backup_interval_days": "number",
      "max_backups": "number"
    },
    "steam_tweaks": {
      "disable_overlay": "boolean",
      "disable_telemetry": "boolean",
      "disable_crash_reporter": "boolean",
      "optimize_networking": "boolean",
      "memory_optimization": "boolean"
    }
  },
  "advanced": {
    "debug_mode": "boolean",
    "verbose_logging": "boolean",
    "performance_monitoring": "boolean",
    "ffi_logging": "boolean",
    "registry_backup": "boolean",
    "safe_mode": "boolean"
  },
  "paths": {
    "config_dir": "string",
    "log_dir": "string",
    "backup_dir": "string",
    "cache_dir": "string",
    "temp_dir": "string"
  },
  "hotkeys": {
    "global_launch_steam": {
      "enabled": "boolean",
      "key": "string",
      "modifiers": ["string"],
      "key_code": "string"
    }
  },
  "profiles": {
    "string": {
      "name": "string",
      "launch_args": ["string"],
      "environment": {
        "string": "string"
      },
      "description": "string"
    }
  },
  "metadata": {
    "created": "string",
    "last_modified": "string",
    "last_used": "string | null",
    "version_created": "string",
    "total_launches": "number",
    "successful_launches": "number"
  }
}
```

### Launch History (launch_history.json)

```json
{
  "version": "1.0.0",
  "metadata": {
    "total_launches": "number",
    "successful_launches": "number",
    "failed_launches": "number",
    "first_launch": "string | null",
    "last_launch": "string | null",
    "average_duration_ms": "number",
    "total_duration_ms": "number"
  },
  "sessions": [
    {
      "id": "string",
      "timestamp": "string",
      "version": "string",
      "steam": {
        "path": "string",
        "version": "string",
        "build_id": "string"
      },
      "launch_config": {
        "profile": "string",
        "arguments": ["string"],
        "environment_variables": {
          "string": "string"
        },
        "working_directory": "string",
        "priority": "string",
        "timeout_ms": "number"
      },
      "system": {
        "os": "string",
        "architecture": "string",
        "memory_gb": "number",
        "cpu_cores": "number",
        "gpu": "string",
        "available_memory_mb": "number",
        "cpu_usage_percent": "number"
      },
      "execution": {
        "start_time": "string",
        "end_time": "string",
        "duration_ms": "number",
        "success": "boolean",
        "exit_code": "number",
        "error_message": "string | null",
        "warning_messages": ["string"]
      },
      "process": {
        "process_id": "number",
        "parent_process_id": "number",
        "command_line": "string",
        "working_set_mb": "number",
        "peak_working_set_mb": "number",
        "cpu_time_ms": "number",
        "handles_count": "number",
        "threads_count": "number"
      },
      "steam_features": {
        "overlay_enabled": "boolean",
        "big_picture_mode": "boolean",
        "vr_mode": "boolean",
        "steam_workshop": "boolean",
        "steam_cloud": "boolean",
        "auto_updates": "boolean"
      },
      "performance": {
        "startup_time_ms": "number",
        "initialization_time_ms": "number",
        "ui_load_time_ms": "number",
        "memory_peak_mb": "number",
        "cpu_peak_percent": "number",
        "disk_io_mb": "number",
        "network_usage_mb": "number"
      },
      "validation": {
        "steam_installation_valid": "boolean",
        "registry_keys_found": "boolean",
        "steam_files_valid": "boolean",
        "permissions_ok": "boolean",
        "antivirus_interference": "boolean",
        "firewall_blocking": "boolean"
      },
      "user_agent": {
        "kurak_version": "string",
        "gui_version": "string",
        "backend_version": "string",
        "system_version": "string"
      },
      "metadata": {
        "launch_source": "string",
        "user_initiated": "boolean",
        "auto_launch": "boolean",
        "profile_used": "string",
        "custom_settings": "boolean",
        "debug_mode": "boolean",
        "verbose_logging": "boolean"
      }
    }
  ],
  "statistics": {
    "by_hour": {
      "string": "number"
    },
    "by_day": {
      "string": "number"
    },
    "by_month": {
      "string": "number"
    },
    "by_launch_args": {
      "string": "number"
    },
    "by_environment": {
      "string": "number"
    },
    "error_frequency": {
      "string": "number"
    }
  },
  "patterns": {
    "most_common_args": ["string"],
    "most_common_errors": ["string"],
    "peak_usage_hours": ["number"],
    "success_rate_by_time": {
      "string": "number"
    }
  },
  "recent_errors": ["string"],
  "performance_metrics": {
    "startup_time_ms": ["number"],
    "launch_time_ms": ["number"],
    "memory_usage_mb": ["number"],
    "cpu_usage_percent": ["number"]
  }
}
```

## Error Codes

### Rust Backend Errors
- `BackendInitFailed`: Failed to initialize backend service
- `ConfigLoadFailed`: Failed to load configuration file
- `ConfigSaveFailed`: Failed to save configuration file
- `SteamDetectionFailed`: Failed to detect Steam installation
- `SteamValidationFailed`: Steam installation validation failed
- `LaunchRecordFailed`: Failed to record launch session
- `UpdateCheckFailed`: Failed to check for updates

### C++ System Errors
- `ProcessLaunchFailed`: Failed to launch process
- `ProcessNotFound`: Process not found
- `ProcessTerminationFailed`: Failed to terminate process
- `RegistryAccessFailed`: Failed to access registry
- `SteamLaunchFailed`: Failed to launch Steam
- `SteamTerminationFailed`: Failed to terminate Steam
- `EnvironmentVariableFailed`: Failed to set environment variable

### C# GUI Errors
- `GuiInitializationFailed`: Failed to initialize GUI
- `BackendConnectionFailed`: Failed to connect to backend
- `ConfigurationLoadFailed`: Failed to load configuration
- `SteamStatusCheckFailed`: Failed to check Steam status
- `LoggingInitializationFailed`: Failed to initialize logging

## Integration Examples

### C# to Rust FFI
```csharp
[DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
public static extern int kurak_backend_init();

[DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
public static extern IntPtr kurak_get_steam_path();

[DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
public static extern void kurak_free_string(IntPtr ptr);
```

### C# to C++ FFI
```csharp
[DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
public static extern int InitializeSystem();

[DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
public static extern int LaunchSteamProcess([MarshalAs(UnmanagedType.LPWStr)] string path, 
                                           [MarshalAs(UnmanagedType.LPWStr)] string args);
```

This comprehensive API reference provides all the information needed to understand, extend, and integrate with the Kurak Steam bootstrapper system.
