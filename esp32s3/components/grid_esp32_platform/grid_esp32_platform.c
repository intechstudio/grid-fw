/*
 * SPDX-FileCopyrightText: 2021-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "grid_esp32_platform.h"

#include "esp_heap_caps.h"

#include "rom/ets_sys.h" // For ets_printf

#include "esp_timer.h"

// #include "hal/cpu_hal.h"

#include "esp_cpu.h"
#include "esp_efuse.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "esp_private/system_internal.h" // for esp_reset_reason_set_hint(), read by the tinyuf2 bootloader
#include "esp_random.h"
#include "esp_system.h"
#include "soc/rtc_cntl_reg.h" // for RTC_CNTL_OPTION1_REG/RTC_CNTL_FORCE_DOWNLOAD_BOOT
#include "soc/soc.h"          // for REG_SET_BIT

#include "driver/gpio.h"

#include "grid_esp32_adc.h"
#include "grid_esp32_pins.h"
#include "grid_platform.h"

#include "grid_protocol.h"
#include "grid_ui.h"

static const char* TAG = "grid_esp32_platform";

void* grid_platform_allocate_volatile(size_t size) {

  void* handle = heap_caps_malloc(size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

  // ets_printf("ADDRESS: %lx\r\n", handle);

  if (handle == NULL) {

    ets_printf("MALLOC FAILED");

    while (1) {
    }
  }

  return handle;
}

uint64_t IRAM_ATTR grid_platform_rtc_get_micros(void) { return esp_timer_get_time(); }

uint64_t IRAM_ATTR grid_platform_rtc_get_diff(uint64_t t1, uint64_t t2) { return ((t1 << 1) - (t2 << 1)) >> 1; }

uint64_t IRAM_ATTR grid_platform_rtc_get_elapsed_time(uint64_t told) { return grid_platform_rtc_get_diff(grid_platform_rtc_get_micros(), told); }

uint32_t IRAM_ATTR grid_platform_get_cycles() { return esp_cpu_get_cycle_count(); }

uint32_t IRAM_ATTR grid_platform_get_cycles_per_us() { return CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ; }

void IRAM_ATTR grid_platform_printf_nonprint(const uint8_t* src, size_t size) {

  for (size_t i = 0; i < size; ++i) {

    if (src[i] < 32) {

      char hex[2];
      grid_platform_byte_to_hex(src[i], hex);
      ets_printf("[%c%c]", hex[0], hex[1]);

    } else {

      ets_printf("%c", src[i]);
    }
  }
}

uint32_t grid_platform_get_hwcfg_bit(uint8_t n) {

  gpio_set_direction(GRID_ESP32_PINS_HWCFG_SHIFT, GPIO_MODE_OUTPUT);
  gpio_set_direction(GRID_ESP32_PINS_HWCFG_CLOCK, GPIO_MODE_OUTPUT);
  gpio_set_direction(GRID_ESP32_PINS_HWCFG_DATA, GPIO_MODE_INPUT);

  gpio_set_level(GRID_ESP32_PINS_HWCFG_SHIFT, 0);
  gpio_set_level(GRID_ESP32_PINS_HWCFG_CLOCK, 1);

  ets_delay_us(40);

  gpio_set_level(GRID_ESP32_PINS_HWCFG_SHIFT, 1);

  ets_delay_us(10);

  uint8_t level = 0;
  for (uint8_t i = 0; i < n + 1; ++i) {

    gpio_set_level(GRID_ESP32_PINS_HWCFG_CLOCK, 0);

    level = gpio_get_level(GRID_ESP32_PINS_HWCFG_DATA);

    ets_delay_us(10);
    gpio_set_level(GRID_ESP32_PINS_HWCFG_CLOCK, 1);
    ets_delay_us(10);
  }

  return level > 0;
}

uint32_t grid_platform_get_hwcfg() {

  gpio_set_direction(GRID_ESP32_PINS_HWCFG_SHIFT, GPIO_MODE_OUTPUT);
  gpio_set_direction(GRID_ESP32_PINS_HWCFG_CLOCK, GPIO_MODE_OUTPUT);
  gpio_set_direction(GRID_ESP32_PINS_HWCFG_DATA, GPIO_MODE_INPUT);

  gpio_set_level(GRID_ESP32_PINS_HWCFG_SHIFT, 0);
  gpio_set_level(GRID_ESP32_PINS_HWCFG_CLOCK, 1);

  ets_delay_us(40);

  gpio_set_level(GRID_ESP32_PINS_HWCFG_SHIFT, 1);

  ets_delay_us(10);

  uint8_t hwcfg = 0;
  for (uint8_t i = 0; i < 8; ++i) {

    gpio_set_level(GRID_ESP32_PINS_HWCFG_CLOCK, 0);

    uint8_t level = gpio_get_level(GRID_ESP32_PINS_HWCFG_DATA);
    hwcfg |= ((level > 0) << i);

    ets_delay_us(10);
    gpio_set_level(GRID_ESP32_PINS_HWCFG_CLOCK, 1);
    ets_delay_us(10);
  }

  ESP_LOGI(TAG, "HWCFG value: %d", hwcfg);
  return hwcfg;
}

void grid_platform_get_id(uint32_t id[4]) {

  uint8_t block[32] = {0};

  if (ESP_OK == esp_efuse_read_block(EFUSE_BLK1, block, 0, 6 * 8)) {
    ESP_LOGI(TAG, "EFUSE_BLK1 READ OK");
  } else {
    ESP_LOGW(TAG, "EFUSE_BLK1 READ NOK");
    return;
  }

  ESP_LOGI(TAG, "MAC: %02x:%02x:%02x:%02x:%02x:%02x", block[0], block[1], block[2], block[3], block[4], block[5]);

  memset(id, 0, sizeof(uint32_t[4]));
  memcpy(id, block, 6);
}

uint8_t grid_platform_get_random_8() {
  uint32_t random_number = esp_random();
  return random_number % 256;
}

void grid_platform_delay_ms(uint32_t ms) { ets_delay_us(ms * 1000); }

void grid_platform_delay_us(uint32_t us) { ets_delay_us(us); }

uint8_t grid_platform_get_reset_cause() { return 0; }

// Not implemented: ESP-IDF's bootloader-to-app handoff goes through its own MMU/cache setup, not a
// plain ARM-style vector-table jump, and whether DRAM genuinely survives it unverified-safe to assume.
// The "uf2" factory partition (esp32s3/bootloader/partitions-8MB.csv): tinyuf2's own 2nd-stage
// bootloader, built with the same src/ghostfat.c every port shares. Unlike D51/RP2350's flash, this
// isn't memory-mapped for the running app (that's the ota_0/ota_1 partition instead), so reading it
// goes through esp_partition_read(), not a raw pointer.
static const esp_partition_t* grid_esp32_bootloader_partition(void) {
  static const esp_partition_t* partition = NULL;
  static uint8_t partition_looked_up = 0;
  if (!partition_looked_up) {
    partition = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, NULL);
    partition_looked_up = 1;
  }
  return partition;
}

uint8_t grid_platform_get_bootloader_scan_size(uint32_t* length) {
  const esp_partition_t* partition = grid_esp32_bootloader_partition();
  if (partition == NULL) {
    return 0;
  }
  *length = partition->size;
  return 1;
}

uint8_t grid_platform_bootloader_flash_read(uint32_t offset, uint8_t* dst, uint32_t len) {
  const esp_partition_t* partition = grid_esp32_bootloader_partition();
  if (partition == NULL) {
    return 0;
  }
  return esp_partition_read(partition, offset, dst, len) == ESP_OK;
}

void grid_platform_printf(char const* fmt, ...) {

  va_list ap;

  char temp[1012] = {0};

  va_start(ap, fmt);

  vsnprintf(temp, 1012, fmt, ap);

  va_end(ap);

  ets_printf(temp);
}

uint8_t grid_platform_disable_grid_transmitter(uint8_t direction) {

  ets_printf("grid_platform_disable_grid_transmitter NOT IMPLEMENTED!!!\r\n");
  return 1;
}

uint8_t grid_platform_stop_grid_transmitter(uint8_t direction) { return 1; }

uint8_t grid_platform_reset_grid_transmitter(uint8_t direction) { return 1; }

uint8_t grid_platform_enable_grid_transmitter(uint8_t direction) {

  ets_printf("grid_platform_enable_grid_transmitter NOT IMPLEMENTED!!!\r\n");
  return 1;
}

void grid_platform_system_reset() { esp_restart(); }

// Reset reason hint, read by the tinyuf2 2nd-stage bootloader (ports/espressif/bootloader_components) to force booting
// the UF2 factory partition instead of the normal OTA slot. See grid-fw CLAUDE.md's ESP32 partition layout notes.
uint8_t grid_platform_system_reset_to_tinyuf2_bootloader() {
  enum { APP_REQUEST_UF2_RESET_HINT = 0x11F2 };
  (void)esp_reset_reason(); // required for the linker to keep esp_reset_reason_set_hint()
  esp_reset_reason_set_hint((esp_reset_reason_t)APP_REQUEST_UF2_RESET_HINT);
  esp_restart();
  return 1; // unreached
}

// RTC_CNTL_OPTION1_REG's FORCE_DOWNLOAD_BOOT bit (in the RTC power domain, survives a software reset)
// forces the next boot into the ROM's own UART serial download mode (the esptool protocol),
// regardless of GPIO0 strapping -- no physical access needed.
uint8_t grid_platform_system_reset_to_rom_bootloader() {
  REG_SET_BIT(RTC_CNTL_OPTION1_REG, RTC_CNTL_FORCE_DOWNLOAD_BOOT);
  esp_restart();
  return 1; // unreached
}

uint8_t IRAM_ATTR grid_platform_get_adc_bit_depth() { return 12; }

void grid_platform_mux_init(uint8_t mux_positions_bm) { grid_esp32_adc_mux_init(&grid_esp32_adc_state, mux_positions_bm); }

void IRAM_ATTR grid_platform_mux_write(uint8_t index) {

  grid_esp32_adc_state.mux_index = index;
  grid_esp32_adc_mux_update(&grid_esp32_adc_state);
}

bool grid_ui_touch_state_any(void* state);

const grid_ui_element_state_any_t grid_ui_element_state_anys[GRID_PARAMETER_ELEMENT_COUNT] = {
    [GRID_PARAMETER_ELEMENT_TOUCH] = grid_ui_touch_state_any,
};

void grid_ui_touch_state_reset(void* state);

const grid_ui_element_state_reset_t grid_ui_element_state_resets[GRID_PARAMETER_ELEMENT_COUNT] = {
    [GRID_PARAMETER_ELEMENT_TOUCH] = grid_ui_touch_state_reset,
};
