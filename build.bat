@echo off
setlocal enabledelayedexpansion

echo ========================================
echo Kurak - Steam Bootstrapper Build Script
echo ========================================
echo.

REM Set build configuration
set BUILD_CONFIG=Release
set BUILD_PLATFORM=x64
set OUTPUT_DIR=bin\%BUILD_CONFIG%

REM Check for required tools
echo Checking build requirements...

REM Check for Rust
rustc --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: Rust compiler not found. Please install Rust from https://rustup.rs/
    pause
    exit /b 1
)
echo ✓ Rust compiler found

REM Check for .NET SDK
dotnet --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: .NET SDK not found. Please install .NET 8.0 SDK
    pause
    exit /b 1
)
echo ✓ .NET SDK found

REM Check for CMake
cmake --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: CMake not found. Please install CMake
    pause
    exit /b 1
)
echo ✓ CMake found

REM Check for Visual Studio Build Tools or MSBuild
where msbuild >nul 2>&1
if errorlevel 1 (
    echo WARNING: MSBuild not found in PATH. Trying to find Visual Studio...
    for /f "tokens=*" %%i in ('where /r "C:\Program Files*" msbuild.exe') do (
        set MSBUILD_PATH=%%i
        goto :msbuild_found
    )
    echo ERROR: MSBuild not found. Please install Visual Studio Build Tools
    pause
    exit /b 1
) else (
    set MSBUILD_PATH=msbuild
)
:msbuild_found
echo ✓ MSBuild found

echo.
echo Starting build process...
echo.

REM Create output directories
if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"
if not exist "%OUTPUT_DIR%\KurakBackend" mkdir "%OUTPUT_DIR%\KurakBackend"
if not exist "%OUTPUT_DIR%\KurakSystem" mkdir "%OUTPUT_DIR%\KurakSystem"
if not exist "%OUTPUT_DIR%\KurakGUI" mkdir "%OUTPUT_DIR%\KurakGUI"

REM Build Rust Backend
echo Building Rust Backend...
cd KurakBackend
cargo build --release
if errorlevel 1 (
    echo ERROR: Rust backend build failed
    cd ..
    pause
    exit /b 1
)
cd ..
echo ✓ Rust Backend built successfully

REM Copy Rust backend to output
copy "KurakBackend\target\release\kurak_backend.dll" "%OUTPUT_DIR%\KurakBackend\"
if errorlevel 1 (
    echo WARNING: Failed to copy Rust backend DLL
)

REM Build C++ System Module
echo Building C++ System Module...
if not exist "KurakSystem\build" mkdir "KurakSystem\build"
cd KurakSystem\build

cmake .. -G "Visual Studio 17 2022" -A %BUILD_PLATFORM%
if errorlevel 1 (
    echo ERROR: CMake configuration failed
    cd ..\..
    pause
    exit /b 1
)

cmake --build . --config %BUILD_CONFIG%
if errorlevel 1 (
    echo ERROR: C++ system module build failed
    cd ..\..
    pause
    exit /b 1
)
cd ..\..
echo ✓ C++ System Module built successfully

REM Copy C++ system module to output
copy "KurakSystem\build\%BUILD_CONFIG%\KurakSystem.dll" "%OUTPUT_DIR%\KurakSystem\"
if errorlevel 1 (
    echo WARNING: Failed to copy C++ system module DLL
)

REM Build C# GUI
echo Building C# GUI...
cd KurakGUI
dotnet publish -c %BUILD_CONFIG% -r win-%BUILD_PLATFORM% --self-contained true -o ..\%OUTPUT_DIR%\KurakGUI
if errorlevel 1 (
    echo ERROR: C# GUI build failed
    cd ..
    pause
    exit /b 1
)
cd ..
echo ✓ C# GUI built successfully

REM Copy configuration files
echo Copying configuration files...
if not exist "%OUTPUT_DIR%\config" mkdir "%OUTPUT_DIR%\config"
if not exist "%OUTPUT_DIR%\config\profiles" mkdir "%OUTPUT_DIR%\config\profiles"
if not exist "%OUTPUT_DIR%\logs" mkdir "%OUTPUT_DIR%\logs"

copy "config\*.json" "%OUTPUT_DIR%\config\"
copy "config\profiles\*.json" "%OUTPUT_DIR%\config\profiles\"
copy "logs\README.md" "%OUTPUT_DIR%\logs\"

REM Copy assets
if not exist "%OUTPUT_DIR%\Assets" mkdir "%OUTPUT_DIR%\Assets"
copy "KurakGUI\Assets\*" "%OUTPUT_DIR%\Assets\" 2>nul

REM Create version info file
echo Creating version information...
echo Kurak - Steam Bootstrapper v1.0 > "%OUTPUT_DIR%\VERSION.txt"
echo Build Date: %DATE% %TIME% >> "%OUTPUT_DIR%\VERSION.txt"
echo Build Configuration: %BUILD_CONFIG% >> "%OUTPUT_DIR%\VERSION.txt"
echo Build Platform: %BUILD_PLATFORM% >> "%OUTPUT_DIR%\VERSION.txt"
echo. >> "%OUTPUT_DIR%\VERSION.txt"
echo Components: >> "%OUTPUT_DIR%\VERSION.txt"
echo - Rust Backend: v1.0.0 >> "%OUTPUT_DIR%\VERSION.txt"
echo - C++ System Module: v1.0.0 >> "%OUTPUT_DIR%\VERSION.txt"
echo - C# GUI: v1.0.0 >> "%OUTPUT_DIR%\VERSION.txt"

echo.
echo ========================================
echo Build completed successfully!
echo ========================================
echo.
echo Output directory: %OUTPUT_DIR%
echo.
echo To run Kurak:
echo   cd %OUTPUT_DIR%\KurakGUI
echo   .\Kurak.exe
echo.
echo To create an installer, run:
echo   .\create-installer.bat
echo.
pause
