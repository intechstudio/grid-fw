#ifndef GRID_SYS_H
#define GRID_SYS_H

#include <stdint.h>

#define MS_TO_US 1000

#define GRID_SYS_BANK_MAXNUMBER 4

// Long enough for infoUf2File's whole static block: the version line (two git-describe strings,
// tinyuf2's and tinyusb's own), plus Model/Board-ID/Date, up to (not including) Flash Size's value.
#define GRID_SYS_BOOTLOADER_INFO_MAXLEN 256

enum grid_rx_type {
  GRID_RX_TYPE_MIDIVOICE,
  GRID_RX_TYPE_MIDISYSEX,
  GRID_RX_TYPE_MIDIRTM,
  GRID_RX_TYPE_EVENTVIEW,
  GRID_RX_TYPE_COUNT,
};

enum grid_rx_features {
  GRID_RX_MODE_FORWARD_FROM_USB = 0x01,
  GRID_RX_MODE_HANDLE_EXTERNAL = 0x02,
  GRID_RX_MODE_HANDLE_INTERNAL = 0x04,
};

struct grid_sys_model {

  uint8_t reset_cause;

  uint8_t editor_connected;

  uint8_t rx_mode[GRID_RX_TYPE_COUNT];

  uint8_t bank_activebank_number;

  uint8_t mapmodestate;

  uint32_t uniqueid_array[4];

  uint8_t bank_active_changed;

  uint8_t bank_setting_changed_flag;

  uint8_t bank_enabled[GRID_SYS_BANK_MAXNUMBER];

  uint8_t bank_color_r[GRID_SYS_BANK_MAXNUMBER];
  uint8_t bank_color_g[GRID_SYS_BANK_MAXNUMBER];
  uint8_t bank_color_b[GRID_SYS_BANK_MAXNUMBER];

  uint8_t bank_activebank_valid;

  uint8_t bank_activebank_color_r;
  uint8_t bank_activebank_color_g;
  uint8_t bank_activebank_color_b;

  uint8_t bank_init_flag;

  uint32_t hwfcg;

  int8_t module_x;
  int8_t module_y;
  uint8_t module_rot;

  char bootloader_info[GRID_SYS_BOOTLOADER_INFO_MAXLEN];
  uint8_t bootloader_info_found;
};

extern struct grid_sys_model grid_sys_state;

void grid_sys_init(struct grid_sys_model* sys);

uint8_t grid_sys_get_bank_num(struct grid_sys_model* sys);
uint8_t grid_sys_get_bank_next(struct grid_sys_model* sys);

uint8_t grid_sys_get_editor_connected_state(struct grid_sys_model* sys);
void grid_sys_set_editor_connected_state(struct grid_sys_model* sys, uint8_t state);

uint8_t grid_sys_get_rx_mode(struct grid_sys_model* sys, uint8_t type);
void grid_sys_set_rx_mode(struct grid_sys_model* sys, uint8_t type, uint8_t mode);

int8_t grid_sys_get_module_x(struct grid_sys_model* sys);
int8_t grid_sys_get_module_y(struct grid_sys_model* sys);
uint8_t grid_sys_get_module_rot(struct grid_sys_model* sys);

void grid_sys_set_module_x(struct grid_sys_model* sys, int8_t x);
void grid_sys_set_module_y(struct grid_sys_model* sys, int8_t y);
void grid_sys_set_module_rot(struct grid_sys_model* sys, uint8_t rot);

void grid_sys_set_module_absolute_position(struct grid_sys_model* sys, uint8_t sx, uint8_t sy, uint8_t rot, uint8_t portrot);

uint8_t grid_sys_get_bank_red(struct grid_sys_model* sys);
uint8_t grid_sys_get_bank_gre(struct grid_sys_model* sys);
uint8_t grid_sys_get_bank_blu(struct grid_sys_model* sys);

void grid_sys_set_bank_red(struct grid_sys_model* sys, uint8_t red);
void grid_sys_set_bank_gre(struct grid_sys_model* sys, uint8_t gre);
void grid_sys_set_bank_blu(struct grid_sys_model* sys, uint8_t blu);

void grid_sys_set_bank(struct grid_sys_model* sys, uint8_t value);

uint32_t grid_sys_get_hwcfg(struct grid_sys_model* sys);
uint32_t grid_sys_get_id(struct grid_sys_model* sys, uint32_t* return_array);

void grid_sys_find_bootloader_info(struct grid_sys_model* sys);
const char* grid_sys_get_bootloader_info(struct grid_sys_model* sys);

int grid_hwcfg_module_is_bu16(struct grid_sys_model* sys);
int grid_hwcfg_module_is_ef44(struct grid_sys_model* sys);
int grid_hwcfg_module_is_en16(struct grid_sys_model* sys);
int grid_hwcfg_module_is_octv(struct grid_sys_model* sys);
int grid_hwcfg_module_is_zona(struct grid_sys_model* sys);
int grid_hwcfg_module_is_pbf4(struct grid_sys_model* sys);
int grid_hwcfg_module_is_po16(struct grid_sys_model* sys);
int grid_hwcfg_module_is_tek2(struct grid_sys_model* sys);
int grid_hwcfg_module_is_vsnx(struct grid_sys_model* sys);
int grid_hwcfg_module_is_vsnl(struct grid_sys_model* sys);
int grid_hwcfg_module_is_vsnr(struct grid_sys_model* sys);
int grid_hwcfg_module_is_vsn2(struct grid_sys_model* sys);
int grid_hwcfg_module_is_vsnx_rev_a(struct grid_sys_model* sys);
int grid_hwcfg_module_is_rev_h(struct grid_sys_model* sys);
int grid_hwcfg_module_encoder_is_detent(struct grid_sys_model* sys);
int grid_hwcfg_module_encoder_dir(struct grid_sys_model* sys);
int grid_hwcfg_module_has_lcd0(struct grid_sys_model* sys);
int grid_hwcfg_module_has_lcd1(struct grid_sys_model* sys);
int grid_hwcfg_module_has_lcd(struct grid_sys_model* sys);
int grid_hwcfg_module_is_po16_reverse_polarity(struct grid_sys_model* sys);

#endif /* GRID_SYS_H */
