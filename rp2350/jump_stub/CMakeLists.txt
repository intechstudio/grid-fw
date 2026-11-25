add_executable(grid_rp2350_jump_stub
    jump_stub.c
)

# Default link address (flash's start): a normal pico-sdk app, so picotool/the build gives it the same
# valid IMAGE_DEF our own app gets -- this is what the bootrom boots when no other bootloader is present.
# pico_stdlib pulls in the runtime/syscall shims (crt0, newlib stubs) every pico-sdk app needs, even
# though this one never calls into libc itself.
target_link_libraries(grid_rp2350_jump_stub PRIVATE pico_stdlib hardware_structs)

pico_add_extra_outputs(grid_rp2350_jump_stub)

# No USB, no stdio: this never runs long enough to use either.
pico_enable_stdio_uart(grid_rp2350_jump_stub 0)
pico_enable_stdio_rtt(grid_rp2350_jump_stub 0)
