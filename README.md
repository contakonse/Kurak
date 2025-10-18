# Kurak - Steam Bootstrapper

A full-featured Windows Steam bootstrapper designed for power users, built with a modular architecture using C++, C#, and Rust.

## Architecture

### Modules

- **C# WPF GUI** (`KurakGUI/`) - Main user interface and application orchestration
- **Rust Backend** (`KurakBackend/`) - Configuration handling, async tasks, and update checks
- **C++ System** (`KurakSystem/`) - Low-level process handling, Steam hooks, and environment tweaks

### Features

- Automatic Steam installation detection via Windows registry
- Customizable command-line arguments for Steam launches
- JSON-based configuration system
- Comprehensive logging
- Optional pre-launch scripts and environment variable tweaks
- Modular design with clear FFI boundaries

## Building

See individual module README files for build instructions.

## Configuration

The application uses JSON configuration files located in the user's AppData directory:
- `config.json` - Main configuration
- `launch_history.json` - Launch history and statistics
- `logs/` - Application logs

## License

MIT License
