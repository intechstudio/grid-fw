#ifndef GRID_PLATFORM_H
#define GRID_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

#define GRID_UI_CONFIG_PATH "config.toml"

#ifdef GRID_RP2350

#define GRID_IRAM_ATTR __attribute__((section(".time_critical.")))
#define GRID_DRAM_ATTR

#elif GRID_ESP32

#define GRID_IRAM_ATTR IRAM_ATTR
#define GRID_DRAM_ATTR DRAM_ATTR

#else

#define GRID_IRAM_ATTR
#define GRID_DRAM_ATTR

#endif

extern void grid_platform_set_lfs(void* lfs);

extern void* grid_platform_fopen(const char* pathname, const char* mode);

extern int grid_platform_fclose(void* stream);

extern size_t grid_platform_fwrite(const void* ptr, size_t size, size_t nmemb, void* stream);

extern size_t grid_platform_fread(void* ptr, size_t size, size_t nmemb, void* stream);

extern long grid_platform_ftell(void* stream);

extern int grid_platform_fseek(void* stream, long offset, int whence);

extern void grid_platform_clearerr(void* stream);

extern int grid_platform_ferror(void* stream);

extern int grid_platform_getc(void* stream);

extern int grid_platform_ungetc(int c, void* stream);

extern int grid_platform_fflush(void* stream);

extern int grid_platform_remove(const char* pathname);

extern int grid_platform_rename(const char* oldpath, const char* newpath);

extern void* grid_platform_opendir(const char* name);

extern int grid_platform_closedir(void* dirp);

extern void* grid_platform_readdir(void* dirp);

extern const char* grid_platform_file_info_name(void* info);

extern uint8_t grid_platform_file_info_type(void* info);

extern uint32_t grid_platform_file_info_size(void* info);

extern void grid_platform_delay_ms(uint32_t ms);

extern void grid_platform_delay_us(uint32_t ms);

extern void grid_platform_printf(char const* fmt, ...);

extern void grid_platform_printf_nonprint(const uint8_t* src, size_t size);

extern void grid_platform_get_id(uint32_t id[4]);

extern uint32_t grid_platform_get_hwcfg();

extern uint32_t grid_platform_get_hwcfg_bit(uint8_t n);

extern uint8_t grid_platform_get_random_8();

extern uint8_t grid_platform_get_reset_cause();

extern uint64_t grid_platform_rtc_get_micros();

extern uint64_t grid_platform_rtc_get_diff(uint64_t t1, uint64_t t2);

extern uint64_t grid_platform_rtc_get_elapsed_time(uint64_t told);

extern void grid_platform_nvm_defrag();

extern void grid_platform_system_reset();

// Reboots straight into the tinyuf2 2nd-stage bootloader. Does not return on success. Returns 0
// without resetting if this platform has no tinyuf2 bootloader actually present to reboot into
// (e.g. RP2350 running grid_rp2350_jump_stub instead) -- the caller must report that, not retry.
extern uint8_t grid_platform_system_reset_to_tinyuf2_bootloader();

// Reboots straight into the chip's own ROM/mask-ROM bootloader (e.g. RP2350's BOOTSEL/picoboot).
// Does not return on success. Returns 0 without resetting if this platform has no such bootloader
// at all (e.g. SAMD51/D51) or it isn't implemented yet (e.g. ESP32's UART serial download mode).
extern uint8_t grid_platform_system_reset_to_rom_bootloader();

// Size of the bootloader's own flash region, to scan for its infoUf2File banner string. Returns 0
// if this platform has no known tinyuf2-style bootloader region to look for one in.
extern uint8_t grid_platform_get_bootloader_scan_size(uint32_t* length);

// Reads `len` bytes starting at `offset` (relative to the bootloader region's own start) into dst.
// Not necessarily a raw pointer dereference -- e.g. on ESP32 this is the "uf2" factory partition,
// which isn't memory-mapped for the running app the way D51/RP2350's flash is, so it goes through
// esp_partition_read() instead. Returns 0 on failure.
extern uint8_t grid_platform_bootloader_flash_read(uint32_t offset, uint8_t* dst, uint32_t len);

extern uint32_t grid_platform_get_frame_len(uint8_t dir);

extern void grid_platform_send_frame(void* swsr, uint32_t size, uint8_t dir);

extern uint8_t grid_platform_stop_grid_transmitter(uint8_t dir);

extern uint8_t grid_platform_reset_grid_transmitter(uint8_t dir);

extern void* grid_platform_allocate_volatile(size_t size);

extern char* grid_platform_read_file_contents(const char* path);

extern int grid_platform_write_file_contents(const char* buf, const char* path);

extern void* grid_platform_dir_first(const char* path);

extern void grid_platform_delete_script_files_all();

extern void grid_platform_nvm_erase();

extern void grid_platform_nvm_format_and_mount();

extern const char* grid_platform_get_base_path();

extern int grid_platform_mkdir(const char* path);

extern int grid_platform_lsdir(const char* path);

extern int grid_platform_stat(const char* path, void** statbuf);

extern uint8_t grid_platform_get_nvm_state();

extern uint8_t grid_platform_erase_nvm_next();

extern void grid_platform_lcd_set_backlight(uint8_t backlight);

extern uint8_t grid_platform_get_adc_bit_depth();

extern void grid_platform_mux_init(uint8_t mux_positions_bm);

extern void grid_platform_mux_write(uint8_t index);

extern void grid_platform_id_to_hex(const uint8_t* id, uint8_t byte_count, char* out);

extern void grid_platform_byte_to_hex(uint8_t byte, char out[2]);

extern int grid_platform_mxt_read(uint16_t addr, uint16_t size, uint8_t* dest);

extern int grid_platform_mxt_write(uint16_t addr, uint16_t size, uint8_t* src);

extern int grid_platform_mxt_read_async(uint16_t addr, uint16_t size, uint8_t* dest);

#endif /* GRID_PLATFORM_H */
