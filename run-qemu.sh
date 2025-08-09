#!/usr/bin/env bash
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
BUILD_DIR="$HERE/build"

if [ ! -f "$BUILD_DIR/kernel.bin" ]; then
  make -C "$HERE"
fi

QEMU=${QEMU:-qemu-system-aarch64}

"$QEMU" \
  -machine virt,virtualization=on \
  -cpu max \
  -nographic \
  -serial mon:stdio \
  -smp 1 \
  -m 512M \
  -kernel "$BUILD_DIR/kernel.bin" \
  -no-reboot \
  -d unimp,guest_errors \
  -semihosting-config enable=off,target=native


