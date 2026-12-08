add_executable(grid_rp2350_bootloader_stub
    bootloader_stub.c
)

target_link_libraries(grid_rp2350_bootloader_stub PRIVATE pico_stdlib hardware_structs)

pico_add_extra_outputs(grid_rp2350_bootloader_stub)

# No USB, no stdio: this never runs long enough to use either.
pico_enable_stdio_uart(grid_rp2350_bootloader_stub 0)
pico_enable_stdio_rtt(grid_rp2350_bootloader_stub 0)
