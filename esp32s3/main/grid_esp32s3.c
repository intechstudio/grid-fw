/*
 * SPDX-FileCopyrightText: 2021-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

// must be last freertos relevant header to avoid #error
#include "esp_freertos_hooks.h"

#include "grid_allocator.h"
#include "grid_platform.h"
#include "grid_transport.h"

#include "grid_ui.h"
#include "grid_ui_button.h"
#include "grid_ui_endless.h"
#include "grid_ui_system.h"

#include "esp_log.h"
#include "rom/ets_sys.h"

#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "driver/ledc.h"
#include "driver/uart.h"
#include "esp_chip_info.h"
#include "esp_efuse.h"
#include "esp_flash.h"
#include "esp_private/esp_psram_extram.h"
#include "esp_psram.h"

#include "grid_esp32_lcd.h"
#include "grid_esp32_led.h"
#include "grid_esp32_module_bu16.h"
#include "grid_esp32_module_ef44.h"
#include "grid_esp32_module_en16.h"
#include "grid_esp32_module_octv.h"
#include "grid_esp32_module_pbf4.h"
#include "grid_esp32_module_po16.h"
#include "grid_esp32_module_vsnx.h"
#include "grid_esp32_module_zona.h"
#include "grid_esp32_nvm.h"
#include "grid_esp32_port.h"
#include "grid_esp32_swd.h"
#include "grid_esp32_touch.h"
#include "grid_esp32_usb.h"
#include "pico_firmware.h"

#include "grid_ain.h"
#include "grid_led.h"
#include "grid_lua_api.h"
#include "grid_module.h"
#include "grid_msg.h"
#include "grid_port.h"
#include "grid_protocol.h"
#include "grid_sys.h"
#include "grid_usb.h"

#include "vmp_def.h"
#include "vmp_tag.h"

static const char* TAG = "main";

// module task priority must be the lowest to make it run most of the time
#define MODULE_TASK_PRIORITY 0
#define LED_TASK_PRIORITY 2
#define PORT_TASK_PRIORITY 0 // same as idle

static bool periodic_rtc_ms_cb(struct gptimer_t*, const gptimer_alarm_event_data_t*, void*) {

  grid_ui_rtc_ms_tick_time(&grid_ui_state);

  if (gpio_get_level(GRID_ESP32_PINS_MAPMODE)) {
    grid_ui_rtc_ms_mapmode_handler(&grid_ui_state, 0);
  } else {
    grid_ui_rtc_ms_mapmode_handler(&grid_ui_state, 1);
  }

  return false;
}

static void periodic_rtc_ms_init() {

  gptimer_handle_t tmr = NULL;
  gptimer_config_t tmr_cfg = {
      .clk_src = GPTIMER_CLK_SRC_DEFAULT,
      .direction = GPTIMER_COUNT_UP,
      .resolution_hz = 1000000,
  };
  ESP_ERROR_CHECK(gptimer_new_timer(&tmr_cfg, &tmr));

  gptimer_event_callbacks_t cbs = {
      .on_alarm = periodic_rtc_ms_cb,
  };
  ESP_ERROR_CHECK(gptimer_register_event_callbacks(tmr, &cbs, NULL));

  gptimer_alarm_config_t alarm_cfg = {
      .reload_count = 0,
      .alarm_count = 1000,
      .flags.auto_reload_on_alarm = true,
  };
  ESP_ERROR_CHECK(gptimer_set_alarm_action(tmr, &alarm_cfg));

  ESP_ERROR_CHECK(gptimer_enable(tmr));
  ESP_ERROR_CHECK(gptimer_start(tmr));
}

void system_init_core_2_task(void* arg) {

  grid_esp32_swd_pico_pins_init(GRID_ESP32_PINS_RP_SWCLK, GRID_ESP32_PINS_RP_SWDIO, GRID_ESP32_PINS_RP_CLOCK);
  grid_esp32_swd_pico_clock_init(LEDC_TIMER_0, LEDC_CHANNEL_0);
  grid_esp32_swd_pico_program_sram(GRID_ESP32_PINS_RP_SWCLK, GRID_ESP32_PINS_RP_SWDIO, pico_firmware, pico_firmware_len);

  vTaskDelete(NULL);
}

bool idle_hook(void) {

  portYIELD();
  return 0;
}

static void log_checkpoint(const char* str) {

  size_t free_size = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  int integrity = heap_caps_check_integrity_all(true);
  size_t highwater = uxTaskGetStackHighWaterMark(NULL);
  ESP_LOGI(TAG, "===== %s, free mem: %u (integrity: %d), highwater: %u", str, free_size, integrity, highwater);
  if (highwater < 512) {
    ESP_LOGE(TAG, "highwatermark low: %u < 512", highwater);
  }
}

void grid_esp32_print_chip_info() {

  esp_chip_info_t chip_info;
  esp_chip_info(&chip_info);

  ESP_LOGI(TAG, "This is %s chip, ", CONFIG_IDF_TARGET);

  ESP_LOGI(TAG, "with %d cores, ", chip_info.cores);

  char* has_bt = chip_info.features & CHIP_FEATURE_BT ? "/BT" : "";
  char* has_ble = chip_info.features & CHIP_FEATURE_BLE ? "/BLE" : "";
  ESP_LOGI(TAG, "WiFi%s%s, ", has_bt, has_ble);

  ESP_LOGI(TAG, "silicon rev %d, ", chip_info.revision);

  uint32_t size_flash_chip = 0;
  esp_flash_get_size(NULL, &size_flash_chip);
  char* flash_location = chip_info.features & CHIP_FEATURE_EMB_FLASH ? "embedded" : "external";
  ESP_LOGI(TAG, "%uMB %s flash, ", (unsigned int)size_flash_chip >> 20, flash_location);

  ESP_LOGI(TAG, "free heap: %u.", (unsigned int)esp_get_free_heap_size());
}

static void grid_esp32_setup_rom_log_scheme(void) {
  // Configure ROM bootloader to only log when GPIO is high.
  // This speeds up boot by suppressing ROM logs on normal boots.
  // We handle this in firmware instead of via CONFIG_BOOT_ROM_LOG_ON_GPIO_HIGH
  // to avoid ESP-IDF bug: https://github.com/espressif/esp-idf/issues/12894
  // The fix was supposedly merged but never actually made it to the main branch.
  // IMPORTANT: sdkconfig must have CONFIG_BOOT_ROM_LOG_ALWAYS_ON=y (the default).
  // Do NOT set CONFIG_BOOT_ROM_LOG_ON_GPIO_HIGH in sdkconfig - it will crash.
  esp_err_t err = esp_efuse_set_rom_log_scheme(ESP_EFUSE_ROM_LOG_ON_GPIO_HIGH);

  switch (err) {
  case ESP_OK:
    ESP_LOGI(TAG, "ROM log scheme set to GPIO_HIGH");
    break;
  case ESP_ERR_INVALID_STATE:
    // eFuse already burned - this is expected after first boot
    ESP_LOGD(TAG, "ROM log eFuse already configured");
    break;
  case ESP_ERR_NOT_SUPPORTED:
    // Chip doesn't support this feature (e.g., ESP32)
    ESP_LOGD(TAG, "ROM log scheme not supported on this chip");
    break;
  default:
    ESP_LOGW(TAG, "Unexpected error setting ROM log scheme: %s", esp_err_to_name(err));
    break;
  }
}

struct grid_utask_timer timer_led;

struct grid_utask_timer timer_format;

static bool grid_utask_format(struct grid_utask_timer* timer) {

  if (!grid_utask_timer_elapsed(timer)) {
    return false;
  }

  if (gpio_get_level(GRID_ESP32_PINS_MAPMODE) == 0) {

    grid_alert_all_set(&grid_led_state, GRID_LED_COLOR_YELLOW_DIM, 1000);
    grid_alert_all_set_frequency(&grid_led_state, 4);
    grid_esp32_utask_led(&timer_led);
    grid_platform_nvm_format_and_mount();
    vTaskDelay(pdMS_TO_TICKS(500));
    grid_esp32_utask_led(&timer_led);
  }

  return true;
}

void app_main(void) {

  // Configure task timers
  timer_led = (struct grid_utask_timer){
      .last = grid_platform_rtc_get_micros(),
      .period = 9500, // 10000 really, but FreeRTOS is currently 100 Hz
  };
  timer_format = (struct grid_utask_timer){
      .last = grid_platform_rtc_get_micros(),
      .period = GRID_PARAMETER_MAPMODE_TIMEOUT_us,
  };
  struct grid_utask_timer timer_t37 = (struct grid_utask_timer){
      .last = grid_platform_rtc_get_micros(),
      .period = 1000000,
  };

  // Allocate profiler & assign its interface
  vmp_buf_malloc(&vmp, 100, sizeof(struct vmp_evt_t));
  struct vmp_reg_t reg = {
      .evt_serialized_size = vmp_evt_serialized_size,
      .evt_serialize = vmp_evt_serialize,
      .fwrite = vmp_fwrite,
  };
  bool vmp_flushed = false;

  // set console baud rate
  ESP_ERROR_CHECK(uart_set_baudrate(UART_NUM_0, 2000000ul));
  vTaskDelay(1);

  esp_log_level_set("*", ESP_LOG_INFO);

  grid_esp32_setup_rom_log_scheme();

  TaskHandle_t core2_task_hdl;
  xTaskCreatePinnedToCore(system_init_core_2_task, "swd_init", 1024 * 3, NULL, 4, &core2_task_hdl, 1);

  // grid_lcd_hardware_init();

  gpio_set_direction(16, GPIO_MODE_OUTPUT);
  gpio_set_level(16, 1);
  gpio_set_pull_mode(16, GPIO_PULLUP_ONLY);

  esp_log_level_set("*", ESP_LOG_INFO);

  SemaphoreHandle_t lua_busy_semaphore = xSemaphoreCreateBinary();
  SemaphoreHandle_t ui_bulk_semaphore = xSemaphoreCreateBinary();

  void grid_common_semaphore_lock_fn(void* arg) {

    while (xSemaphoreTake((SemaphoreHandle_t)arg, 0) != pdTRUE) {
      portYIELD();
    };
  }

  void grid_common_semaphore_release_fn(void* arg) { xSemaphoreGive((SemaphoreHandle_t)arg); }

  bool grid_common_semaphore_try_fn(void* arg) { return xSemaphoreTake((SemaphoreHandle_t)arg, 0); }

  grid_platform_printf("");
  log_checkpoint("MAIN START");

  grid_esp32_print_chip_info();

  gpio_set_direction(GRID_ESP32_PINS_MAPMODE, GPIO_MODE_INPUT);
  gpio_pullup_en(GRID_ESP32_PINS_MAPMODE);

  log_checkpoint("SYS START");
  grid_sys_init(&grid_sys_state);

  log_checkpoint("PSRAM INIT");
  if (grid_hwcfg_module_is_vsnx(&grid_sys_state)) {

    log_checkpoint("PSRAM SCREEN MODULE");

    ESP_ERROR_CHECK(esp_psram_init());

    esp_err_t r = esp_psram_extram_add_to_heap_allocator();
    if (r != ESP_OK) {
      ESP_LOGE(TAG, "app_main() failed to add external RAM to heap");
      abort();
    }
  }

  size_t psram_size = esp_psram_get_size();
  ESP_LOGI(TAG, "PSRAM size: %d bytes\n", psram_size);

  log_checkpoint("UI INIT");
  if (grid_hwcfg_module_is_po16(&grid_sys_state)) {
    grid_module_po16_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_bu16(&grid_sys_state)) {
    grid_module_bu16_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_pbf4(&grid_sys_state)) {
    grid_module_pbf4_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_en16(&grid_sys_state)) {
    grid_module_en16_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_ef44(&grid_sys_state)) {
    grid_module_ef44_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_octv(&grid_sys_state)) {
    grid_module_octv_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_zona(&grid_sys_state)) {
    grid_module_zona_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_vsnl(&grid_sys_state)) {
    grid_module_vsnl_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_vsnr(&grid_sys_state)) {
    grid_module_vsnr_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_vsn2(&grid_sys_state)) {
    grid_module_vsn2_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_tek2(&grid_sys_state)) {
    grid_module_tek2_ui_init(&grid_ain_state, &grid_led_state, &grid_ui_state);
  } else {
    ets_printf("UI Init failed: Unknown Module %d\r\n", grid_sys_get_hwcfg(&grid_sys_state));
  }

  grid_ui_semaphore_init(&grid_ui_state.bulk_semaphore, (void*)ui_bulk_semaphore, grid_common_semaphore_lock_fn, grid_common_semaphore_release_fn, grid_common_semaphore_try_fn);

  grid_led_set_pin(&grid_led_state, 21);
  grid_esp32_led_start(grid_led_get_pin(&grid_led_state));

  grid_esp32_usb_init();

  // GRID MODULE INITIALIZATION SEQUENCE

  log_checkpoint("NVM START");
  grid_esp32_nvm_mount(&grid_esp32_nvm_state, false);

  log_checkpoint("MSG START");
  grid_msg_model_init(&grid_msg_state);

  log_checkpoint("LUA INIT");
  grid_lua_init(&grid_lua_state, NULL, NULL);
  grid_lua_semaphore_init(&grid_lua_state, (void*)lua_busy_semaphore, grid_common_semaphore_lock_fn, grid_common_semaphore_release_fn);

  // ================== START: grid_module_pbf4_init() ================== //

  const int PORT_COUNT = 6;
  grid_transport_malloc(&grid_transport_state, PORT_COUNT);

  grid_port_init(&grid_transport_state.ports[0], GRID_PORT_USART, GRID_PORT_NORTH);
  grid_port_init(&grid_transport_state.ports[1], GRID_PORT_USART, GRID_PORT_EAST);
  grid_port_init(&grid_transport_state.ports[2], GRID_PORT_USART, GRID_PORT_SOUTH);
  grid_port_init(&grid_transport_state.ports[3], GRID_PORT_USART, GRID_PORT_WEST);
  grid_port_init(&grid_transport_state.ports[4], GRID_PORT_UI, 0);
  grid_port_init(&grid_transport_state.ports[5], GRID_PORT_USB, 0);

  log_checkpoint("BANK INIT");
  grid_sys_set_bank(&grid_sys_state, 0);
  ets_delay_us(2000);

  xSemaphoreGive(ui_bulk_semaphore);

  log_checkpoint("GUI INIT");

  // Initialize font
  if (grid_hwcfg_module_is_vsnx(&grid_sys_state)) {
    grid_font_init(&grid_font_state);
  }

  uint32_t width = LCD_HRES;
  uint32_t height = LCD_VRES;
  uint32_t size = width * height * GRID_GUI_BYTES_PPX;

  struct grid_gui_model* guis = grid_gui_states;
  struct grid_esp32_lcd_model* lcds = grid_esp32_lcd_states;

  // Initialize GUI at index 0, if necessary
  if (grid_hwcfg_module_has_lcd0(&grid_sys_state)) {
    uint8_t* buf = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    grid_gui_init(&guis[0], &lcds[0], buf, size, width, height);
    grid_gui_clear(&guis[0], grid_gui_color_from_rgb(0, 0, 0));
    grid_gui_swap_set(&guis[0], true);
  }

  // Initialize GUI panel at index 1, if necessary
  if (grid_hwcfg_module_has_lcd1(&grid_sys_state)) {
    uint8_t* buf = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    grid_gui_init(&guis[1], &lcds[1], buf, size, width, height);
    grid_gui_clear(&guis[1], grid_gui_color_from_rgb(0, 0, 0));
    grid_gui_swap_set(&guis[1], true);
  }

  while (!grid_utask_format(&timer_format)) {
  }

  log_checkpoint("LOAD PAGE ZERO");

  // Load page zero
  grid_ui_bulk_start_with_state(&grid_ui_state, grid_ui_bulk_page_load, 0, 0, NULL);
  grid_ui_bulk_flush(&grid_ui_state);

  log_checkpoint("PORT TASK INIT");

  TaskHandle_t port_task_hdl;

  // Was 10240: this task runs grid_decode_immediate_to_ui -> grid_lua_dostring,
  // i.e. any immediate-exec Lua call (including decode_image_from_file's
  // synchronous stb_image decode, grid_lua_api_gui.c) executes on this stack,
  // inline in grid_esp32_port_task's own loop (grid_esp32_port.c) - not on
  // "main" as originally assumed. 10240 overflowed on the very first
  // decode_image_from_file call, on top of this task's own substantial
  // pre-existing baseline (SPI slave, USB, MIDI, transport routing across 6
  // ports, Lua GC stepping, UI event dispatch). Raised generously here so a
  // real high-water-mark measurement (see grid_esp32_port_task) can actually
  // be taken instead of crashing before one is captured - right-size once
  // that data exists, same as was done for the lcd task's 16K.
  xTaskCreatePinnedToCore(grid_esp32_port_task, "port", 1024 * 24, NULL, PORT_TASK_PRIORITY, &port_task_hdl, 1);

  log_checkpoint("MODULE INIT");

  if (grid_hwcfg_module_is_po16(&grid_sys_state)) {
    grid_esp32_module_po16_init(&grid_sys_state, &grid_ui_state, &grid_esp32_adc_state, &grid_config_state, &grid_cal_state);
  } else if (grid_hwcfg_module_is_bu16(&grid_sys_state)) {
    grid_esp32_module_bu16_init(&grid_sys_state, &grid_ui_state, &grid_esp32_adc_state, &grid_config_state, &grid_cal_state);
  } else if (grid_hwcfg_module_is_pbf4(&grid_sys_state)) {
    grid_esp32_module_pbf4_init(&grid_sys_state, &grid_ui_state, &grid_esp32_adc_state, &grid_config_state, &grid_cal_state);
  } else if (grid_hwcfg_module_is_en16(&grid_sys_state)) {
    grid_esp32_module_en16_init(&grid_sys_state, &grid_ui_state, &grid_esp32_encoder_state);
  } else if (grid_hwcfg_module_is_ef44(&grid_sys_state)) {
    grid_esp32_module_ef44_init(&grid_sys_state, &grid_ui_state, &grid_esp32_adc_state, &grid_esp32_encoder_state, &grid_config_state, &grid_cal_state);
  } else if (grid_hwcfg_module_is_octv(&grid_sys_state)) {
    grid_esp32_module_octv_init(&grid_sys_state, &grid_ui_state, &grid_esp32_adc_state, &grid_esp32_encoder_state, &grid_config_state, &grid_cal_state);
  } else if (grid_hwcfg_module_is_zona(&grid_sys_state)) {
    grid_esp32_module_zona_init(&grid_sys_state, &grid_ui_state);
  } else if (grid_hwcfg_module_is_tek2(&grid_sys_state) || grid_hwcfg_module_is_vsnx(&grid_sys_state)) {
    grid_esp32_module_vsnx_init(&grid_sys_state, &grid_ui_state, &grid_esp32_adc_state, &grid_config_state, &grid_cal_state, grid_esp32_lcd_states);
  } else {
    ets_printf("Task Init failed: Unknown Module %d\r\n", grid_sys_get_hwcfg(&grid_sys_state));
  }

  log_checkpoint("UI TASK DONE");

  if (grid_hwcfg_module_is_vsnx(&grid_sys_state)) {

    TaskHandle_t lcd_task_hdl;

    // 16K, not 4K: stb_image's PNG/zlib decode (grid_image_draw/grid_image_draw_from_file)
    // puts a ~4KB stbi__zbuf (two ~2KB Huffman tables) on the stack by itself, several
    // frames deep in the decode call chain — 4K total overflowed on the first real PNG
    // decode (double-exception panic, unrelated-looking crash from corrupted stack memory).
    //
    // Measured via the high-water-mark logging in grid_esp32_lcd_task (grid_esp32_lcd.c):
    // worst case seen was ~9.7KB used (boot + text/graphics primitives + a PNG decode),
    // leaving ~6.7KB (~41%) margin at 16K. PNG cost is dominated by stbi__zbuf's fixed
    // size, not image dimensions (a 120x89 custom PNG used almost exactly as much stack
    // as the embedded 320x240 one) — so this margin should hold for other PNG sizes too.
    // BMP decode is shallow (no measurable stack increase). JPEG's own worst case wasn't
    // isolated by this measurement (its cost stayed below the pre-existing text/graphics
    // baseline) - if that matters later, measure it first thing on a fresh boot, before
    // any other drawing sets a lower high-water mark to hide behind.
    xTaskCreatePinnedToCore(grid_esp32_lcd_task, "lcd", 1024 * 16, NULL, MODULE_TASK_PRIORITY, &lcd_task_hdl, 0);

    log_checkpoint("LCD TASK DONE");
  }

  // Initialize 1 kHz timer
  periodic_rtc_ms_init();

  log_checkpoint("INIT COMPLETE");

  // Register idle hook to force yield from idle task to lowest priority task
  esp_register_freertos_idle_hook_for_cpu(idle_hook, 0);
  esp_register_freertos_idle_hook_for_cpu(idle_hook, 1);

  // log_checkpoint("TRACE START");

  // TRACE CONFIG GPIO 40, 41, 4Mbaud,

  // esp_apptrace_init();

  // SEGGER_SYSVIEW_RecordSystime();
  // SEGGER_SYSVIEW_SendTaskList();
  // SEGGER_SYSVIEW_SendNumModules();

  // SEGGER_SYSVIEW_Start();

  gpio_set_direction(GPIO_NUM_0, GPIO_MODE_INPUT);
  gpio_pullup_en(GPIO_NUM_0);

  log_checkpoint("MAIN LOOP");

  // Temporary measurement, not a permanent fixture: decode_image_from_file
  // (grid_lua_api_gui.c) runs stb_image's PNG/zlib decode synchronously on
  // whatever task calls it, i.e. this one - the same ~7-10KB worst case that
  // required growing the lcd task's stack to 16K (grid_esp32_lcd.c).
  // CONFIG_ESP_MAIN_TASK_STACK_SIZE was originally 8192 (never sized with
  // this in mind) and overflowed on the very first decode_image_from_file
  // call - collateral damage landed on an unrelated neighboring task
  // ("port"), not a clean canary hit on main itself, which is why this
  // instrumentation matters: log only on a new worst case, exercise
  // decode_image_from_file plus normal main-task load, then confirm real
  // margin at the now-bumped 16384 (sdkconfig) instead of assuming it's
  // enough. Remove once that's confirmed (or once log_checkpoint's own
  // <512-byte warning gives enough ongoing coverage - it currently only
  // checkpoints before this loop starts, never inside it).
  UBaseType_t main_stack_headroom_min = (UBaseType_t)-1;
  uint32_t main_loop_counter = 0;

  while (1) {

    ++main_loop_counter;
    if ((main_loop_counter & 0xff) == 0) {
      UBaseType_t headroom = uxTaskGetStackHighWaterMark(NULL);
      if (headroom < main_stack_headroom_min) {
        main_stack_headroom_min = headroom;
        grid_platform_printf("main task stack headroom: %u bytes free (new worst case)\n", (unsigned int)(headroom * sizeof(StackType_t)));
      }
    }

    // Flush the profiler output if it becomes full
    if (!vmp_flushed && vmp.size == vmp.capacity) {

      portMUX_TYPE spinlock = portMUX_INITIALIZER_UNLOCKED;
      portENTER_CRITICAL(&spinlock);

      vmp_serialize_start(&reg);
      vmp_buf_serialize_and_write(&vmp, &reg);
      vmp_uid_str_serialize_and_write(VMP_UID_COUNT, VMP_ASSOC, &reg);
      vmp_serialize_close(&reg);

      portEXIT_CRITICAL(&spinlock);

      vmp_flushed = true;
    }

    // Run microtasks
    grid_esp32_utask_led(&timer_led);

    // Run UI protothreads
    grid_ui_bulk_process(&grid_ui_state);

    if (grid_hwcfg_module_is_zona(&grid_sys_state)) {
      grid_esp32_touch_poll(&grid_esp32_touch_state);
    }

    vTaskDelay(1);
  }

  // Deallocate profiler
  vmp_buf_free(&vmp);

  ESP_LOGI(TAG, "===== MAIN COMPLETE =====");
}
