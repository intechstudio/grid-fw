#!/bin/sh

mkdir -p rp2350/build

rm -f rp2350/build/main/grid_rp2350.*
rm -f rp2350/build/jump_stub/grid_rp2350_jump_stub.*

cmake -S rp2350 -B rp2350/build

if [ $? -ne 0 ] ; then
	exit 1
fi

make -C rp2350/build

if [ $? -ne 0 ] ; then
	exit 1
fi

echo "Built rp2350/build/main/grid_rp2350.uf2"
echo "Built rp2350/build/jump_stub/grid_rp2350_jump_stub.uf2"

# Build ONE combined image (stub, padded to the 32K boot region, then the app) and convert it in a
# single picotool pass, so every UF2 block shares one consistent numBlocks header field.
# Concatenating the two separately-generated .uf2 files instead does NOT work: each one's blocks carry
# their own numBlocks (tinyuf2's src/ghostfat.c uf2_write_block() only accepts a numBlocks value once --
# a later block with a different value poisons state->numBlocks to 0xffffffff, so numWritten can never
# reach it and the device never calls board_dfu_complete(), getting stuck in the "writing" indicator
# forever). Safe to drop on any board state regardless: behind a tinyuf2-style bootloader, the stub's
# blocks (below the app start) are refused and only the app portion is written; with no bootloader
# present, the bootrom boots the stub directly and it jumps straight to the app.
cp rp2350/build/jump_stub/grid_rp2350_jump_stub.bin rp2350/build/stub_padded.bin
truncate -s 32768 rp2350/build/stub_padded.bin
cat rp2350/build/stub_padded.bin rp2350/build/main/grid_rp2350.bin > rp2350/build/grid_rp2350_combined.bin
rm rp2350/build/stub_padded.bin

picotool uf2 convert rp2350/build/grid_rp2350_combined.bin -t bin rp2350/build/grid_rp2350_combined.uf2 -o 0x10000000 --family rp2350-arm-s --platform rp2350

if [ $? -ne 0 ] ; then
	exit 1
fi

echo "Built rp2350/build/grid_rp2350_combined.uf2"
