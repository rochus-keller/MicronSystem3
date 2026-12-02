#!/bin/bash

set -e

rm -rf ./build
mkdir -p ./build

../bin/micc --target armv7 --abi default -g --base 0 --runtime ../mic/MIC+.mil -o ./build/Main --out-dir ./build ../arm32outer.micpro ./boot.o

../bin/aosfstool new ./build/disk.img 63
qemu-img resize ./build/disk.img 64M

for FILE in ../rootfs/*; do
    if [ -f "$FILE" ]; then
        ../bin/aosfstool add ./build/disk.img "$FILE"
    fi
done
