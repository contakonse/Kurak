# Kurak User Guide

## Introduction

Kurak is a full-featured Windows Steam bootstrapper designed for power users who want advanced control over their Steam launches. Built with a modern, modular architecture, Kurak provides extensive customization options while maintaining ease of use.

## Features

### Core Features
- **Automatic Steam Detection**: Automatically finds and validates Steam installations
- **Custom Launch Arguments**: Configure custom command-line arguments for Steam
- **Launch Profiles**: Create and manage different launch configurations
- **Process Monitoring**: Monitor Steam process status and performance
- **Launch History**: Track and analyze launch statistics
- **Environment Variables**: Customize environment variables for Steam launches
- **Modern UI**: Clean, Material Design-based interface

### Advanced Features
- **JSON Configuration**: Human-readable configuration files
- **Comprehensive Logging**: Detailed logging with configurable levels
- **Performance Metrics**: Track launch times and resource usage
- **Hotkey Support**: Global hotkeys for quick Steam launching
- **Auto-Update**: Automatic update checking and installation
- **Backup System**: Automatic configuration backup and restore

## Installation

### System Requirements
- Windows 10 or later (64-bit recommended)
- .NET 8.0 Runtime (included in installer)
- Steam installation (any version)
- 100 MB free disk space

### Installation Steps

1. **Download the Installer**
   - Download `Kurak-Setup-v1.0.0.exe` from the releases page

2. **Run the Installer**
   - Right-click the installer and select "Run as administrator"
   - Follow the installation wizard
   - Choose installation directory (default: `C:\Program Files\Kurak`)

3. **Configure Kurak**
   - Launch Kurak from the Start Menu or desktop shortcut
   - Steam installation will be automatically detected
   - Configure your preferred settings

## First Launch

### Startup Sequence

1. **Splash Screen**: Kurak displays a splash screen during initialization
2. **Steam Detection**: Automatic detection of Steam installation
3. **Configuration Load**: Loading of user configuration and profiles
4. **Main Interface**: Display of the main Kurak interface

### Initial Configuration

#### Steam Path Detection
- Kurak automatically searches for Steam in common locations
- Registry entries are checked for Steam installation path
- Manual path specification available if auto-detection fails

#### Default Settings
- **Launch Arguments**: `-silent -no-cef-sandbox -disable-gpu-sandbox`
- **Environment Variables**: Optimized for compatibility
- **Theme**: Dark theme (can be changed to light)
- **Logging**: Info level logging enabled

## User Interface

### Main Window

#### Left Panel - Steam Status
- **Steam Status**: Current running status of Steam
- **Steam Path**: Detected Steam installation path
- **Quick Launch Buttons**: Common launch options
- **Statistics**: Launch history and success rates

#### Right Panel - Configuration Tabs

##### Launch Configuration Tab
- **Launch Arguments**: Customize command-line arguments
- **Environment Variables**: Set environment variables for Steam
- **Save/Reset**: Save changes or reset to defaults

##### Launch History Tab
- **Session List**: Detailed launch history
- **Success/Failure**: Launch outcome tracking
- **Duration**: Launch time measurements
- **Error Messages**: Detailed error information

##### Logs Tab
- **Real-time Logs**: Live application logs
- **Log Levels**: Filter by log level
- **Search**: Search through log entries

### Settings Window

#### General Settings
- **Auto-detect Steam**: Enable/disable automatic Steam detection
- **Start with Windows**: Launch Kurak at Windows startup
- **Minimize to Tray**: Minimize to system tray instead of closing

#### Steam Settings
- **Steam Path**: Manual Steam installation path
- **Auto-launch Steam**: Automatically launch Steam when Kurak starts
- **Launch Arguments**: Default launch arguments

#### Appearance Settings
- **Theme**: Dark, Light, or Auto theme selection
- **Primary Color**: Customize primary UI color
- **Window Size**: Remember window size and position

#### Advanced Settings
- **Log Level**: Debug, Info, Warning, Error levels
- **Debug Mode**: Enable detailed debugging information
- **Backup Configuration**: Create configuration backups

## Configuration

### Configuration Files

Kurak stores configuration in JSON format in the user's AppData directory:
- **Location**: `%APPDATA%\Kurak\`
- **Main Config**: `config.json`
- **Launch History**: `launch_history.json`
- **Profiles**: `profiles\*.json`
- **Logs**: `logs\*.log`

### Configuration Structure

#### Main Configuration (`config.json`)
```json
{
  "steam": {
    "install_path": "C:\\Program Files (x86)\\Steam",
    "default_launch_args": ["-silent", "-no-cef-sandbox"]
  },
  "gui": {
    "theme": "dark",
    "primary_color": "deep_purple"
  },
  "features": {
    "auto_update": true,
    "process_monitoring": true
  }
}
```

### Launch Profiles

#### Default Profiles
- **Default**: Standard Steam launch with basic optimizations
- **Gaming**: Performance-optimized configuration for gaming
- **Development**: Debug-friendly configuration for development
- **Minimal**: Lightweight configuration with minimal resource usage

#### Creating Custom Profiles
1. Open Settings → Advanced → Profile Management
2. Click "New Profile"
3. Configure launch arguments and environment variables
4. Save the profile with a descriptive name

#### Profile Configuration Example
```json
{
  "name": "Gaming Mode",
  "launch_arguments": [
    "-silent",
    "-no-cef-sandbox",
    "-disable-gpu-sandbox",
    "-high"
  ],
  "environment_variables": {
    "STEAM_COMPAT_USE_WINED3D": "0",
    "PROTON_USE_WINED3D": "0"
  }
}
```

## Launch Options

### Quick Launch Buttons

#### Launch Steam
- Standard Steam launch with configured arguments
- Uses current profile settings
- Shows launch progress and status

#### Launch Steam (Silent)
- Launches Steam with silent mode arguments
- Minimizes system impact
- Suitable for background Steam usage

#### Big Picture Mode
- Launches Steam directly in Big Picture Mode
- Optimized for controller navigation
- Full-screen interface

#### Terminate Steam
- Safely terminates running Steam process
- Cleans up Steam resources
- Confirms termination before proceeding

### Launch Arguments

#### Common Arguments
- `-silent`: Launch Steam silently without startup window
- `-no-cef-sandbox`: Disable CEF sandbox for better compatibility
- `-disable-gpu-sandbox`: Disable GPU sandbox
- `-bigpicture`: Launch in Big Picture Mode
- `-vr`: Launch in VR mode
- `-console`: Enable Steam console for debugging

#### Advanced Arguments
- `-high`: Set high process priority
- `-threaded`: Enable threaded rendering
- `-disable-features=VizDisplayCompositor`: Disable specific features
- `-single-process`: Run in single process mode

### Environment Variables

#### Steam Compatibility Variables
- `STEAM_COMPAT_USE_WINED3D`: Use WineD3D for compatibility
- `STEAM_COMPAT_FORCE_32BIT`: Force 32-bit mode
- `STEAM_COMPAT_MOUNT_PREFIX`: Mount prefix for Steam libraries
- `STEAM_COMPAT_DATA_PATH`: Data path for Steam compatibility

#### Proton Variables
- `PROTON_USE_WINED3D`: Use WineD3D in Proton
- `PROTON_LOG`: Enable Proton logging
- `PROTON_DEBUG`: Enable Proton debugging
- `DXVK_HUD`: Enable DXVK performance overlay

## Monitoring and Logging

### Process Monitoring

#### Real-time Status
- Steam process detection
- Memory and CPU usage tracking
- Launch time measurement
- Error detection and reporting

#### Performance Metrics
- Launch duration tracking
- Resource usage statistics
- Success/failure rates
- Performance trends

### Logging System

#### Log Levels
- **Trace**: Very detailed debugging information
- **Debug**: Detailed debugging information
- **Info**: General information messages
- **Warning**: Warning messages for potential issues
- **Error**: Error messages for failed operations
- **Fatal**: Critical errors that may cause termination

#### Log Files
- **Daily Rotation**: New log file each day
- **Size Limits**: Maximum 10MB per log file
- **Retention**: 7 days of logs retained
- **Location**: `%APPDATA%\Kurak\logs\`

#### Log Configuration
```json
{
  "logging": {
    "level": "info",
    "file_rotation": {
      "enabled": true,
      "max_files": 7,
      "max_size_mb": 10
    },
    "console_output": true,
    "file_output": true
  }
}
```

## Troubleshooting

### Common Issues

#### Steam Not Detected
1. **Check Steam Installation**: Ensure Steam is properly installed
2. **Manual Path**: Set Steam path manually in Settings
3. **Registry Issues**: Run Steam once to update registry entries
4. **Permissions**: Run Kurak as administrator if needed

#### Launch Failures
1. **Check Arguments**: Verify launch arguments are valid
2. **Environment Variables**: Check for conflicting environment variables
3. **Antivirus**: Temporarily disable antivirus software
4. **Firewall**: Check Windows Firewall settings

#### Performance Issues
1. **Log Level**: Reduce log level to "Warning" or "Error"
2. **Process Monitoring**: Disable if not needed
3. **Backup Settings**: Disable automatic backups
4. **Debug Mode**: Disable debug mode for better performance

### Error Messages

#### "Steam installation not found"
- Steam is not installed or not in expected location
- Solution: Install Steam or set manual path

#### "Failed to launch Steam"
- Steam executable cannot be started
- Solution: Check Steam installation and permissions

#### "Configuration file corrupted"
- JSON configuration file is invalid
- Solution: Reset configuration or restore from backup

### Getting Help

#### Log Files
- Check log files in `%APPDATA%\Kurak\logs\`
- Look for error messages and stack traces
- Include relevant log entries when reporting issues

#### Debug Mode
1. Enable debug mode in Settings → Advanced
2. Reproduce the issue
3. Check debug logs for detailed information

#### Support Channels
- GitHub Issues: Report bugs and request features
- Documentation: Check this guide and other documentation
- Community: Join the Kurak community for help

## Advanced Usage

### Command Line Interface

#### Launch from Command Line
```cmd
Kurak.exe --launch-steam
Kurak.exe --launch-steam --profile gaming
Kurak.exe --launch-steam --args "-silent -bigpicture"
```

#### Configuration Management
```cmd
Kurak.exe --config-path "C:\Custom\Config"
Kurak.exe --backup-config
Kurak.exe --restore-config "backup.json"
```

### Automation

#### Batch Scripts
```batch
@echo off
cd "C:\Program Files\Kurak"
Kurak.exe --launch-steam --silent
```

#### PowerShell Scripts
```powershell
Set-Location "C:\Program Files\Kurak"
& .\Kurak.exe --launch-steam --profile gaming
```

### Integration

#### Windows Task Scheduler
1. Create new task in Task Scheduler
2. Set trigger (login, schedule, etc.)
3. Set action to run Kurak with desired arguments

#### Third-party Tools
- Integration with game launchers
- Custom hotkey software
- System monitoring tools

This comprehensive user guide provides everything needed to effectively use Kurak for advanced Steam management and customization.
