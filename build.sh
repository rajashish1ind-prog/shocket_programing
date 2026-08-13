#!/bin/bash
set -e

echo "========================================================"
echo "🔨 Building Real-Time C++ System Resource Monitor..."
echo "========================================================"

mkdir -p build
cd build
cmake ..
make -j$(sysctl -n hw.ncpu 2>/dev/null || echo 4)

echo "========================================================"
echo "✅ Build Successful! Executable created at build/system_monitor"
echo "🚀 To run server: ./build/system_monitor --port 8080 --rate 100"
echo "========================================================"
