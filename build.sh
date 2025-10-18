#!/bin/bash

# Kurak - Steam Bootstrapper Build Script (Linux/macOS)
# Note: This is primarily a Windows application, but this script provides cross-platform build support

set -e

echo "========================================"
echo "Kurak - Steam Bootstrapper Build Script"
echo "========================================"
echo

# Set build configuration
BUILD_CONFIG="Release"
OUTPUT_DIR="bin/$BUILD_CONFIG"

# Check for required tools
echo "Checking build requirements..."

# Check for Rust
if ! command -v rustc &> /dev/null; then
    echo "ERROR: Rust compiler not found. Please install Rust from https://rustup.rs/"
    exit 1
fi
echo "✓ Rust compiler found"

# Check for .NET SDK
if ! command -v dotnet &> /dev/null; then
    echo "ERROR: .NET SDK not found. Please install .NET 8.0 SDK"
    exit 1
fi
echo "✓ .NET SDK found"

# Check for CMake (for C++ module)
if ! command -v cmake &> /dev/null; then
    echo "ERROR: CMake not found. Please install CMake"
    exit 1
fi
echo "✓ CMake found"

# Check for make or ninja
if command -v make &> /dev/null; then
    BUILD_TOOL="make"
elif command -v ninja &> /dev/null; then
    BUILD_TOOL="ninja"
else
    echo "ERROR: Neither make nor ninja found. Please install one of them"
    exit 1
fi
echo "✓ Build tool ($BUILD_TOOL) found"

echo
echo "Starting build process..."
echo

# Create output directories
mkdir -p "$OUTPUT_DIR"
mkdir -p "$OUTPUT_DIR/KurakBackend"
mkdir -p "$OUTPUT_DIR/KurakSystem"
mkdir -p "$OUTPUT_DIR/KurakGUI"

# Build Rust Backend
echo "Building Rust Backend..."
cd KurakBackend
cargo build --release
if [ $? -ne 0 ]; then
    echo "ERROR: Rust backend build failed"
    exit 1
fi
cd ..
echo "✓ Rust Backend built successfully"

# Copy Rust backend to output
cp "KurakBackend/target/release/libkurak_backend.so" "$OUTPUT_DIR/KurakBackend/" 2>/dev/null || \
cp "KurakBackend/target/release/libkurak_backend.dylib" "$OUTPUT_DIR/KurakBackend/" 2>/dev/null || \
echo "WARNING: Failed to copy Rust backend library"

# Build C++ System Module
echo "Building C++ System Module..."
mkdir -p "KurakSystem/build"
cd "KurakSystem/build"

cmake .. -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=$BUILD_CONFIG
if [ $? -ne 0 ]; then
    echo "ERROR: CMake configuration failed"
    exit 1
fi

if [ "$BUILD_TOOL" = "ninja" ]; then
    ninja
else
    make -j$(nproc)
fi

if [ $? -ne 0 ]; then
    echo "ERROR: C++ system module build failed"
    exit 1
fi

cd ../..
echo "✓ C++ System Module built successfully"

# Copy C++ system module to output
cp "KurakSystem/build/libKurakSystem.so" "$OUTPUT_DIR/KurakSystem/" 2>/dev/null || \
cp "KurakSystem/build/libKurakSystem.dylib" "$OUTPUT_DIR/KurakSystem/" 2>/dev/null || \
echo "WARNING: Failed to copy C++ system module library"

# Build C# GUI
echo "Building C# GUI..."
cd KurakGUI

# Detect runtime identifier
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    RID="linux-x64"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    RID="osx-x64"
else
    RID="linux-x64"
fi

dotnet publish -c $BUILD_CONFIG -r $RID --self-contained true -o "../$OUTPUT_DIR/KurakGUI"
if [ $? -ne 0 ]; then
    echo "ERROR: C# GUI build failed"
    exit 1
fi
cd ..
echo "✓ C# GUI built successfully"

# Copy configuration files
echo "Copying configuration files..."
mkdir -p "$OUTPUT_DIR/config"
mkdir -p "$OUTPUT_DIR/config/profiles"
mkdir -p "$OUTPUT_DIR/logs"

cp "config"/*.json "$OUTPUT_DIR/config/"
cp "config/profiles"/*.json "$OUTPUT_DIR/config/profiles/"
cp "logs/README.md" "$OUTPUT_DIR/logs/"

# Copy assets
mkdir -p "$OUTPUT_DIR/Assets"
cp "KurakGUI/Assets"/* "$OUTPUT_DIR/Assets/" 2>/dev/null || true

# Create version info file
echo "Creating version information..."
cat > "$OUTPUT_DIR/VERSION.txt" << EOF
Kurak - Steam Bootstrapper v1.0
Build Date: $(date)
Build Configuration: $BUILD_CONFIG
Build Platform: $(uname -m)
OS: $(uname -s)

Components:
- Rust Backend: v1.0.0
- C++ System Module: v1.0.0
- C# GUI: v1.0.0
EOF

echo
echo "========================================"
echo "Build completed successfully!"
echo "========================================"
echo
echo "Output directory: $OUTPUT_DIR"
echo
echo "To run Kurak:"
echo "  cd $OUTPUT_DIR/KurakGUI"
echo "  ./Kurak"
echo
echo "Note: This is primarily a Windows application."
echo "Some features may not work on Linux/macOS."
echo
