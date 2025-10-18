# Kurak Build Instructions

## Prerequisites

### Required Software

1. **Rust Toolchain** (1.70 or later)
   - Download from: https://rustup.rs/
   - Verify installation: `rustc --version`

2. **.NET 8.0 SDK**
   - Download from: https://dotnet.microsoft.com/download/dotnet/8.0
   - Verify installation: `dotnet --version`

3. **Visual Studio Build Tools** or **Visual Studio Community**
   - Download from: https://visualstudio.microsoft.com/downloads/
   - Install with "C++ build tools" workload
   - Verify installation: `msbuild -version`

4. **CMake** (3.16 or later)
   - Download from: https://cmake.org/download/
   - Verify installation: `cmake --version`

5. **Git** (for cloning the repository)
   - Download from: https://git-scm.com/downloads

### Optional Software

1. **Inno Setup** (for creating installer)
   - Download from: https://jrsoftware.org/isinfo.php
   - Required only for creating Windows installer

## Build Process

### Automated Build (Recommended)

#### Windows
```batch
# Clone the repository
git clone https://github.com/kurak-team/kurak.git
cd kurak

# Run the build script
build.bat
```

#### Linux/macOS
```bash
# Clone the repository
git clone https://github.com/kurak-team/kurak.git
cd kurak

# Make build script executable
chmod +x build.sh

# Run the build script
./build.sh
```

### Manual Build

#### Step 1: Build Rust Backend
```bash
cd KurakBackend
cargo build --release
cd ..
```

#### Step 2: Build C++ System Module
```bash
cd KurakSystem
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
cd ../..
```

#### Step 3: Build C# GUI
```bash
cd KurakGUI
dotnet publish -c Release -r win-x64 --self-contained true -o ../bin/Release/KurakGUI
cd ..
```

## Build Configuration

### Build Types

- **Debug**: Development builds with debug symbols and assertions
- **Release**: Optimized production builds
- **RelWithDebInfo**: Release builds with debug information

### Platform Targets

- **x64**: 64-bit Windows (recommended)
- **x86**: 32-bit Windows (legacy support)

### Self-Contained Deployment

The C# GUI is built as a self-contained deployment, including:
- .NET runtime
- All required dependencies
- Platform-specific native libraries

## Output Structure

After a successful build, the output will be in the `bin/Release/` directory:

```
bin/Release/
├── KurakGUI/
│   ├── Kurak.exe                 # Main executable
│   ├── KurakBackend.dll          # Rust backend
│   ├── KurakSystem.dll           # C++ system module
│   ├── config/                   # Configuration files
│   ├── Assets/                   # UI assets
│   └── ...                       # .NET runtime and dependencies
├── KurakBackend/
│   └── kurak_backend.dll         # Rust backend library
├── KurakSystem/
│   └── KurakSystem.dll           # C++ system module library
└── VERSION.txt                   # Build information
```

## Creating an Installer

### Windows Installer
```batch
# Ensure Inno Setup is installed
# Run the installer creation script
create-installer.bat
```

This creates a Windows installer (`Kurak-Setup-v1.0.0.exe`) in the `installer/` directory.

### Installer Features
- Automatic dependency installation
- Desktop and Start Menu shortcuts
- Uninstaller
- Registry integration
- Administrator privileges handling

## Development Build

### Debug Build
```batch
# Build debug versions
build.bat Debug
```

### Continuous Development
```batch
# Watch for changes and rebuild
cargo watch -x "build --release" -w KurakBackend/src/
```

### IDE Integration

#### Visual Studio Code
Install recommended extensions:
- Rust Analyzer
- C# Dev Kit
- CMake Tools
- C/C++ Extension Pack

#### Visual Studio
Open the solution file:
- `Kurak.sln` (if available)
- Or open individual projects in their respective directories

## Troubleshooting

### Common Issues

#### 1. Rust Toolchain Issues
```bash
# Update Rust toolchain
rustup update

# Install required components
rustup component add rust-src
```

#### 2. .NET SDK Issues
```bash
# Check installed SDKs
dotnet --list-sdks

# Install specific version
dotnet install 8.0.0
```

#### 3. CMake Configuration Issues
```bash
# Clear CMake cache
rm -rf KurakSystem/build
mkdir KurakSystem/build
cd KurakSystem/build
cmake .. -G "Visual Studio 17 2022" -A x64
```

#### 4. Missing Dependencies
- Ensure all prerequisites are installed
- Check PATH environment variable
- Restart command prompt/terminal after installation

#### 5. Build Failures
```bash
# Clean build artifacts
cargo clean
rm -rf KurakSystem/build
rm -rf bin/

# Rebuild from scratch
build.bat
```

### Build Logs

Build logs are written to:
- Console output during build
- `logs/` directory (if created)
- Visual Studio Output window (when using Visual Studio)

### Performance Optimization

#### Release Build Optimization
- Enable LTO (Link Time Optimization) in Rust
- Use Release configuration for C++
- Optimize .NET assemblies

#### Build Time Optimization
- Use `cargo build --release` for faster builds
- Enable parallel compilation
- Use SSD storage for build directory

## Cross-Platform Building

### Windows Subsystem for Linux (WSL)
```bash
# Install dependencies in WSL
sudo apt update
sudo apt install build-essential cmake

# Build (limited functionality on Linux)
./build.sh
```

### Docker (Future Support)
```dockerfile
# Dockerfile for consistent build environment
FROM mcr.microsoft.com/dotnet/sdk:8.0
# ... additional setup
```

## Continuous Integration

### GitHub Actions
The repository includes GitHub Actions workflows for:
- Automated testing
- Multi-platform builds
- Release packaging
- Code quality checks

### Local CI Simulation
```bash
# Run all tests
cargo test
dotnet test
cmake --build . --target test
```

## Advanced Configuration

### Custom Build Settings

#### Rust Backend
```toml
# KurakBackend/Cargo.toml
[profile.release]
lto = true
codegen-units = 1
panic = "abort"
```

#### C++ System Module
```cmake
# KurakSystem/CMakeLists.txt
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
```

#### C# GUI
```xml
<!-- KurakGUI/KurakGUI.csproj -->
<PropertyGroup>
  <PublishSingleFile>true</PublishSingleFile>
  <SelfContained>true</SelfContained>
</PropertyGroup>
```

This comprehensive build system ensures consistent, reliable builds across different development environments while providing flexibility for customization and optimization.
