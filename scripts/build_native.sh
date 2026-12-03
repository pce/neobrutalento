#!/bin/bash
set -e

echo "=== Building for Native (Linux/macOS) ==="

# Set C++ compiler path (g++-12 on Debian)
export CXX=/usr/bin/g++-12

# Create build directory
mkdir -p build_native
cd build_native

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build the project
echo "Building..."
cmake --build . -j$(nproc)

echo "=== Build complete! ==="
echo "Run ./build_native/al_example to play."
