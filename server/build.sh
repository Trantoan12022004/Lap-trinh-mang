#!/bin/bash

echo "=== Building File Share Server ==="

# Tạo thư mục build
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

# Run CMake
echo "Running CMake..."
cmake ..

if [ $? -ne 0 ]; then
    echo "CMake failed!"
    exit 1
fi

# Build
echo "Building..."
make -j$(nproc)

if [ $? -ne 0 ]; then
    echo "Build failed!"
    exit 1
fi

echo "=== Build successful! ==="
echo "To run the server: cd build && ./FileShareServer ../config.json"
