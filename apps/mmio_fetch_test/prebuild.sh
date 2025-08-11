#!/bin/bash

# Pre-build script for generating position-independent binary functions
# These will be embedded using .incbin in assembly files

RISCV_PREFIX=${RISCV_PREFIX:-riscv64-unknown-elf}
CC=${RISCV_PREFIX}-gcc
OBJCOPY=${RISCV_PREFIX}-objcopy

CFLAGS="-march=rv64gc_zicsr_zifencei -mabi=lp64 -nostdlib -O0"

echo "Pre-building RAM functions..."

# Build RAM function at target address
echo "Building ram_func.bin..."
$CC $CFLAGS -Wl,-Ttext=0x80400000 -nostartfiles ram_func.c -o ram_func.elf
$OBJCOPY -O binary ram_func.elf ram_func.bin

# Build PBMT function at target address  
echo "Building pbmt_func.bin..."
$CC $CFLAGS -Wl,-Ttext=0x80500000 -nostartfiles pbmt_func.c -o pbmt_func.elf
$OBJCOPY -O binary pbmt_func.elf pbmt_func.bin

echo "Pre-build completed. Generated:"
ls -la *.bin *.elf

echo "Now you can run: make with AM framework"