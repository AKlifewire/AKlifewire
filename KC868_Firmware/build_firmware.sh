#!/bin/bash

BOARD=$1

if [ -z "$BOARD" ]; then
  echo "Usage: build_firmware.sh <board>"
  echo "Boards: KC868-A4, KC868-A6, KC868-A8, KC868-A16, KC868-A32, universal"
  exit 1
fi

echo "Building firmware for $BOARD..."
pio run -e $BOARD

if [ $? -eq 0 ]; then
  echo "Build successful!"
  echo "Firmware location: .pio/build/$BOARD/firmware.bin"
else
  echo "Build failed!"
  exit 1
fi
