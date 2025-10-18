# Kurak Architecture

## Overview

Kurak is a full-featured Windows Steam bootstrapper built with a modular architecture using three programming languages: C++, C#, and Rust. Each language serves a specific purpose in the overall system design.

## Architecture Principles

### 1. Separation of Concerns
- **C# WPF GUI**: User interface and application orchestration
- **Rust Backend**: Configuration handling, async tasks, and data management
- **C++ System Module**: Low-level system operations and Steam integration

### 2. Clear Module Boundaries
- Modules communicate through well-defined FFI interfaces
- Each module has specific responsibilities and dependencies
- Minimal coupling between modules

### 3. Platform Optimization
- Native Windows APIs for system operations
- Platform-specific optimizations where beneficial
- Cross-platform compatibility where possible

## Module Details

### C# WPF GUI Module (`KurakGUI/`)

**Purpose**: Primary user interface and application coordination

**Responsibilities**:
- User interface rendering and interaction
- Application lifecycle management
- Configuration UI and settings management
- Launch orchestration and status display
- Logging and history visualization

**Key Components**:
- `App.xaml.cs`: Application initialization and startup
- `MainWindow.xaml`: Primary user interface
- `SplashWindow.xaml`: Startup splash screen
- `SettingsWindow.xaml`: Configuration management
- `AboutWindow.xaml`: Application information

**Dependencies**:
- .NET 8.0 WPF
- Material Design for WPF
- Serilog for logging
- Newtonsoft.Json for configuration

### Rust Backend Module (`KurakBackend/`)

**Purpose**: Configuration management, async operations, and data persistence

**Responsibilities**:
- JSON configuration file handling
- Steam installation detection
- Launch history and statistics
- Async task management
- Update checking and management

**Key Components**:
- `KurakConfig`: Configuration structure and validation
- `LaunchSession`: Launch tracking and history
- `KurakBackend`: Main backend service
- FFI functions for C# interop

**Dependencies**:
- `serde` for JSON serialization
- `tokio` for async operations
- `winreg` for Windows registry access
- `chrono` for date/time handling

### C++ System Module (`KurakSystem/`)

**Purpose**: Low-level system operations and Steam integration

**Responsibilities**:
- Process management and monitoring
- Steam process launching and control
- Windows registry operations
- Environment variable management
- System-level hooks and tweaks

**Key Components**:
- `ProcessManager`: Process lifecycle management
- `SteamLauncher`: Steam-specific operations
- `RegistryManager`: Windows registry access
- `EnvironmentManager`: Environment variable handling
- `Logger`: System-level logging

**Dependencies**:
- Windows API (kernel32, user32, advapi32)
- CMake for build system
- Standard C++ libraries

## Data Flow

### 1. Application Startup
```
C# GUI → Rust Backend → C++ System Module
    ↓         ↓              ↓
  Splash → Config Load → Steam Detection
```

### 2. Steam Launch
```
User Action → C# GUI → Rust Backend → C++ System Module
     ↓           ↓           ↓              ↓
  Button Click → Validate → Load Config → Launch Steam
```

### 3. Configuration Management
```
C# GUI ↔ Rust Backend ↔ JSON Files
   ↓           ↓            ↓
Settings UI → Validation → Persistence
```

## FFI Interfaces

### Rust to C# Interface
```rust
// Rust FFI functions exposed to C#
pub extern "C" fn kurak_backend_init() -> i32;
pub extern "C" fn kurak_get_steam_path() -> *mut c_char;
pub extern "C" fn kurak_free_string(s: *mut c_char);
```

### C++ to C# Interface
```cpp
// C++ DLL exports for C# interop
extern "C" KURAK_API int InitializeSystem();
extern "C" KURAK_API int LaunchSteamProcess(const wchar_t* path, const wchar_t* args);
```

## Configuration System

### Configuration Hierarchy
1. **Default Configuration**: Built-in defaults
2. **User Configuration**: User-customized settings
3. **Profile Configuration**: Named configuration profiles
4. **Runtime Configuration**: Temporary runtime settings

### Configuration Files
- `config.json`: Main configuration file
- `launch_history.json`: Launch statistics and history
- `profiles/*.json`: Named configuration profiles

## Error Handling

### Error Propagation
```
C++ System → Rust Backend → C# GUI
     ↓           ↓           ↓
  System Error → Wrapped Error → User Message
```

### Logging Strategy
- **C# GUI**: Application-level logging with Serilog
- **Rust Backend**: Structured logging with configurable levels
- **C++ System**: System-level logging with file rotation

## Security Considerations

### Process Security
- Steam process isolation
- Privilege escalation prevention
- Safe environment variable handling

### Configuration Security
- Input validation and sanitization
- Secure file permissions
- Registry access controls

## Performance Optimizations

### Memory Management
- RAII patterns in C++
- Rust's ownership system
- .NET garbage collection optimization

### Async Operations
- Non-blocking UI operations
- Async configuration loading
- Background process monitoring

## Extensibility

### Plugin Architecture
- Modular design allows for easy extension
- Clear interfaces for new features
- Configuration-driven feature toggles

### Customization Points
- Launch profiles
- Custom launch arguments
- Environment variable customization
- UI theme customization

## Build System

### Multi-Language Build
- Cargo for Rust modules
- CMake for C++ modules
- MSBuild/dotnet for C# modules
- Unified build scripts

### Dependencies
- Rust toolchain (1.70+)
- .NET 8.0 SDK
- Visual Studio Build Tools or MSBuild
- CMake 3.16+

## Deployment

### Distribution
- Single executable installer
- Self-contained deployment
- Automatic dependency management

### Installation
- Windows installer (Inno Setup)
- Registry integration
- Start menu shortcuts
- Desktop shortcuts (optional)

This architecture provides a robust, maintainable, and extensible foundation for the Kurak Steam bootstrapper while leveraging the strengths of each programming language in the stack.
