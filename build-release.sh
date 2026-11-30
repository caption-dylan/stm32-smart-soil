#!/bin/sh
set -eu

if [ "$#" -ne 0 ]; then
    echo "Usage: $0" >&2
    exit 2
fi

cd "$(dirname "$0")"
for tool in cmake ninja arm-none-eabi-gcc arm-none-eabi-g++; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Missing required tool: $tool" >&2
        exit 1
    fi
done

cmake --preset Release
cmake --build --preset Release
elf="build/Release/stm32-smart-soil.elf"
if [ ! -s "$elf" ]; then
    echo "Firmware missing or empty: $elf" >&2
    exit 1
fi
printf 'Build successful: %s\n' "$elf"
