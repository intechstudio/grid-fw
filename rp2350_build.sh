#!/bin/sh

mkdir -p rp2350/build

rm -f rp2350/build/main/grid_rp2350.*
rm -f rp2350/build/bootloader_stub/grid_rp2350_bootloader_stub.*

cmake -S rp2350 -B rp2350/build

if [ $? -ne 0 ] ; then
	exit 1
fi

make -C rp2350/build

if [ $? -ne 0 ] ; then
	exit 1
fi

echo "Built rp2350/build/main/grid_rp2350.uf2"
echo "Built rp2350/build/bootloader_stub/grid_rp2350_bootloader_stub.uf2"

# Build ONE combined image (stub, padded to the 32K boot region, then the app)
cp rp2350/build/bootloader_stub/grid_rp2350_bootloader_stub.bin rp2350/build/stub_padded.bin
truncate -s 32768 rp2350/build/stub_padded.bin
cat rp2350/build/stub_padded.bin rp2350/build/main/grid_rp2350.bin > rp2350/build/grid_rp2350_combined.bin
rm rp2350/build/stub_padded.bin

picotool uf2 convert rp2350/build/grid_rp2350_combined.bin -t bin rp2350/build/grid_rp2350_combined.uf2 -o 0x10000000 --family rp2350-arm-s --platform rp2350

if [ $? -ne 0 ] ; then
	exit 1
fi

echo "Built rp2350/build/grid_rp2350_combined.uf2"
