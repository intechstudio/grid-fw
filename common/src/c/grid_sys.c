#include "grid_sys.h"

#include <assert.h>
#include <string.h>

#include "grid_platform.h"
#include "grid_protocol.h"

struct grid_sys_model grid_sys_state;

void grid_sys_init(struct grid_sys_model* sys) {

  // PLATFORM SPECIFIC INITIALIZERS

  sys->reset_cause = grid_platform_get_reset_cause();
  sys->hwfcg = grid_platform_get_hwcfg();

  uint32_t uniqueid[4] = {0};
  grid_platform_get_id(uniqueid);

  sys->uniqueid_array[0] = uniqueid[0];
  sys->uniqueid_array[1] = uniqueid[1];
  sys->uniqueid_array[2] = uniqueid[2];
  sys->uniqueid_array[3] = uniqueid[3];

  grid_sys_find_bootloader_info(sys);

  // LOCAL INITIALIZERS

  memset(sys->rx_mode, 0, sizeof(sys->rx_mode));

  sys->module_x = 0; // 0 because this is signed int
  sys->module_y = 0; // 0 because this is signed int
  sys->module_rot = GRID_PARAMETER_DEFAULT_ROTATION;

  sys->bank_color_r[0] = 0;
  sys->bank_color_g[0] = 100;
  sys->bank_color_b[0] = 200;

  sys->bank_color_r[1] = 200;
  sys->bank_color_g[1] = 100;
  sys->bank_color_b[1] = 0;

  sys->bank_color_r[2] = 50;
  sys->bank_color_g[2] = 200;
  sys->bank_color_b[2] = 50;

  sys->bank_color_r[3] = 100;
  sys->bank_color_g[3] = 0;
  sys->bank_color_b[3] = 200;

  sys->bank_enabled[0] = 1;
  sys->bank_enabled[1] = 1;
  sys->bank_enabled[2] = 1;
  sys->bank_enabled[3] = 1;

  sys->bank_activebank_color_r = 0;
  sys->bank_activebank_color_g = 0;
  sys->bank_activebank_color_b = 0;

  sys->mapmodestate = 1;

  sys->bank_active_changed = 0;
  sys->bank_setting_changed_flag = 0;

  sys->bank_init_flag = 0;

  sys->bank_activebank_number = 0;

  sys->editor_connected = 0;
}

uint8_t grid_sys_get_bank_num(struct grid_sys_model* sys) { return sys->bank_activebank_number; }

uint8_t grid_sys_get_editor_connected_state(struct grid_sys_model* sys) { return sys->editor_connected; }
void grid_sys_set_editor_connected_state(struct grid_sys_model* sys, uint8_t state) { sys->editor_connected = state; }

uint8_t grid_sys_get_rx_mode(struct grid_sys_model* sys, uint8_t type) {
  assert(type < GRID_RX_TYPE_COUNT);
  return sys->rx_mode[type];
}

void grid_sys_set_rx_mode(struct grid_sys_model* sys, uint8_t type, uint8_t mode) {
  assert(type < GRID_RX_TYPE_COUNT);
  assert(mode <= (GRID_RX_MODE_HANDLE_EXTERNAL | GRID_RX_MODE_HANDLE_INTERNAL | GRID_RX_MODE_FORWARD_FROM_USB));
  sys->rx_mode[type] = mode;
}

int8_t grid_sys_get_module_x(struct grid_sys_model* sys) { return sys->module_x; }
int8_t grid_sys_get_module_y(struct grid_sys_model* sys) { return sys->module_y; }
uint8_t grid_sys_get_module_rot(struct grid_sys_model* sys) { return sys->module_rot; }

void grid_sys_set_module_x(struct grid_sys_model* sys, int8_t x) { sys->module_x = x; }
void grid_sys_set_module_y(struct grid_sys_model* sys, int8_t y) { sys->module_y = y; }
void grid_sys_set_module_rot(struct grid_sys_model* sys, uint8_t rot) { sys->module_rot = rot; }

void grid_sys_set_module_absolute_position(struct grid_sys_model* sys, uint8_t sx, uint8_t sy, uint8_t rot, uint8_t portrot) {

  assert(portrot < 4);

  // Convert to signed int
  int8_t recv_sx = sx - GRID_PARAMETER_DEFAULT_POSITION;
  int8_t recv_sy = sy - GRID_PARAMETER_DEFAULT_POSITION;

  int8_t sign_x[4] = {-1, -1, 1, 1};
  int8_t sign_y[4] = {-1, 1, 1, -1};

  uint8_t cross = portrot % 2;
  int8_t rot_sx = sign_x[portrot] * (recv_sx * !cross + recv_sy * cross);
  int8_t rot_sy = sign_y[portrot] * (recv_sy * !cross + recv_sx * cross);

  grid_sys_set_module_x(&grid_sys_state, rot_sx);
  grid_sys_set_module_y(&grid_sys_state, rot_sy);
  grid_sys_set_module_rot(&grid_sys_state, rot);
}

uint8_t grid_sys_get_bank_red(struct grid_sys_model* sys) { return sys->bank_activebank_color_r; }

uint8_t grid_sys_get_bank_gre(struct grid_sys_model* sys) { return sys->bank_activebank_color_g; }

uint8_t grid_sys_get_bank_blu(struct grid_sys_model* sys) { return sys->bank_activebank_color_b; }

void grid_sys_set_bank_red(struct grid_sys_model* sys, uint8_t red) { sys->bank_activebank_color_r = red; }
void grid_sys_set_bank_gre(struct grid_sys_model* sys, uint8_t gre) { sys->bank_activebank_color_g = gre; }
void grid_sys_set_bank_blu(struct grid_sys_model* sys, uint8_t blu) { sys->bank_activebank_color_b = blu; }

uint8_t grid_sys_get_bank_next(struct grid_sys_model* sys) {

  uint8_t current_active = grid_sys_get_bank_num(sys);

  for (uint8_t i = 0; i < GRID_SYS_BANK_MAXNUMBER; i++) {

    uint8_t bank_check = (current_active + i + 1) % GRID_SYS_BANK_MAXNUMBER;

    if (sys->bank_enabled[bank_check] == 1) {

      return bank_check;
    }
  }

  return current_active;
}

void grid_sys_set_bank(struct grid_sys_model* sys, uint8_t banknumber) {

  if (banknumber == 255) {

    // mod->bank_activebank_number = 0;
    sys->bank_activebank_valid = 0;

    sys->bank_active_changed = 1;

    sys->bank_activebank_color_r = 127;
    sys->bank_activebank_color_g = 127;
    sys->bank_activebank_color_b = 127;
  } else if (banknumber < GRID_SYS_BANK_MAXNUMBER) {

    sys->bank_init_flag = 1;

    if (sys->bank_enabled[banknumber] == 1) {

      sys->bank_activebank_number = banknumber;
      sys->bank_activebank_valid = 1;

      sys->bank_active_changed = 1;

      sys->bank_activebank_color_r = sys->bank_color_r[sys->bank_activebank_number];
      sys->bank_activebank_color_g = sys->bank_color_g[sys->bank_activebank_number];
      sys->bank_activebank_color_b = sys->bank_color_b[sys->bank_activebank_number];
    }
  }
}

uint32_t grid_sys_get_hwcfg(struct grid_sys_model* sys) { return sys->hwfcg; }

uint32_t grid_sys_get_id(struct grid_sys_model* sys, uint32_t* return_array) {

  return_array[0] = sys->uniqueid_array[0];
  return_array[1] = sys->uniqueid_array[1];
  return_array[2] = sys->uniqueid_array[2];
  return_array[3] = sys->uniqueid_array[3];

  return 1;
}

// infoUf2File (e.g. "TinyUF2 Bootloader v0.26.0\r\nModel: ...\r\nBoard-ID: ...\r\nDate: ...\r\nFlash
// Size: 0x") has a non-zero initializer shorter than its declared size, so its string -- including the
// zero fill C gives the rest of the array -- lives in the bootloader's own flash image as that
// global's .data load address, present unconditionally from whenever the bootloader was flashed,
// regardless of whether DFU mode was ever entered since. It has no fixed/known offset within that
// region, so this scans for its known prefix instead, byte by byte, over whatever region the platform
// says is the bootloader's own flash, reading it in chunks (not necessarily memory-mapped, e.g. ESP32's
// "uf2" factory partition isn't, for the running app) with enough overlap between chunks that the
// prefix is never missed at a chunk boundary.
#define GRID_SYS_BOOTLOADER_SCAN_CHUNK 256

void grid_sys_find_bootloader_info(struct grid_sys_model* sys) {

  static const char signature[] = "TinyUF2 Bootloader ";
  const uint32_t signature_len = sizeof(signature) - 1;

  sys->bootloader_info[0] = '\0';
  sys->bootloader_info_found = 0;

  uint32_t total_len = 0;

  if (!grid_platform_get_bootloader_scan_size(&total_len) || total_len < signature_len) {
    return;
  }

  uint8_t chunk[GRID_SYS_BOOTLOADER_SCAN_CHUNK];
  uint32_t carry = 0;
  uint32_t offset = 0;
  uint32_t match_abs = 0;
  uint8_t found = 0;

  while (offset < total_len && !found) {

    uint32_t to_read = GRID_SYS_BOOTLOADER_SCAN_CHUNK - carry;
    if (to_read > total_len - offset) {
      to_read = total_len - offset;
    }

    if (!grid_platform_bootloader_flash_read(offset, chunk + carry, to_read)) {
      return;
    }

    uint32_t const valid = carry + to_read;

    for (uint32_t i = 0; i + signature_len <= valid; i++) {
      if (memcmp(chunk + i, signature, signature_len) == 0) {
        match_abs = offset - carry + i;
        found = 1;
        break;
      }
    }

    offset += to_read;

    if (!found) {
      uint32_t keep = signature_len - 1;
      if (valid < keep) {
        keep = valid;
      }
      memmove(chunk, chunk + valid - keep, keep);
      carry = keep;
    }
  }

  if (!found) {
    return;
  }

  uint32_t copy_len = sizeof(sys->bootloader_info) - 1;
  if (copy_len > total_len - match_abs) {
    copy_len = total_len - match_abs;
  }

  if (!grid_platform_bootloader_flash_read(match_abs, (uint8_t*)sys->bootloader_info, copy_len)) {
    return;
  }

  // Stop at the first zero fill (see above) instead of the buffer's own end.
  uint32_t str_len = 0;
  while (str_len < copy_len && sys->bootloader_info[str_len] != '\0') {
    str_len++;
  }
  sys->bootloader_info[str_len] = '\0';

  // Drop the trailing "Flash Size: 0x" fragment: it has no closing newline of its own since the
  // hex digits + " bytes" after it only ever get written at runtime, never to flash (see above).
  for (uint32_t j = str_len; j > 0; j--) {
    if (sys->bootloader_info[j - 1] == '\n') {
      sys->bootloader_info[j] = '\0';
      break;
    }
  }

  sys->bootloader_info_found = 1;
}

const char* grid_sys_get_bootloader_info(struct grid_sys_model* sys) { return sys->bootloader_info_found ? sys->bootloader_info : NULL; }

int grid_hwcfg_module_is_bu16(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_BU16_RevB:
  case GRID_MODULE_BU16_RevC:
  case GRID_MODULE_BU16_RevD:
  case GRID_MODULE_BU16_RevH:
  case GRID_MODULE_BU16_RevI:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_ef44(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_EF44_RevA:
  case GRID_MODULE_EF44_RevD:
  case GRID_MODULE_EF44_RevH:
  case GRID_MODULE_EF44_RevI:
  case GRID_MODULE_EF44_ND_RevD:
  case GRID_MODULE_EF44_ND_RevH:
  case GRID_MODULE_EF44_ND_RevI:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_en16(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_EN16_RevA:
  case GRID_MODULE_EN16_RevD:
  case GRID_MODULE_EN16_RevH:
  case GRID_MODULE_EN16_ND_RevA:
  case GRID_MODULE_EN16_ND_RevD:
  case GRID_MODULE_EN16_ND_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_octv(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_OCTV_RevH:
  case GRID_MODULE_OCTV_ND_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_zona(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_ZONA_RevH:
  case GRID_MODULE_ZONA_RevI:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_pbf4(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_PBF4_RevA:
  case GRID_MODULE_PBF4_RevD:
  case GRID_MODULE_PBF4_RevH:
  case GRID_MODULE_PBF4_CD_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_po16(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_PO16_RevB:
  case GRID_MODULE_PO16_RevC:
  case GRID_MODULE_PO16_RevD:
  case GRID_MODULE_PO16_RevH:
  case GRID_MODULE_PO16_CD_RevH:
  case GRID_MODULE_PO16_RevI:
  case GRID_MODULE_PO16_CD_RevI:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_tek2(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_TEK2_RevA:
  case GRID_MODULE_TEK2_RevB:
  case GRID_MODULE_TEK2_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_vsnx(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_TEK1_RevA:
  case GRID_MODULE_VSN1L_RevA:
  case GRID_MODULE_VSN1L_RevB:
  case GRID_MODULE_VSN1L_RevH:
  case GRID_MODULE_VSN1R_RevA:
  case GRID_MODULE_VSN1R_RevB:
  case GRID_MODULE_VSN1R_RevH:
  case GRID_MODULE_VSN2_RevA:
  case GRID_MODULE_VSN2_RevB:
  case GRID_MODULE_VSN2_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_vsnl(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_VSN1L_RevA:
  case GRID_MODULE_VSN1L_RevB:
  case GRID_MODULE_VSN1L_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_vsnr(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_VSN1R_RevA:
  case GRID_MODULE_VSN1R_RevB:
  case GRID_MODULE_VSN1R_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_vsn2(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_VSN2_RevA:
  case GRID_MODULE_VSN2_RevB:
  case GRID_MODULE_VSN2_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_vsnx_rev_a(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_TEK1_RevA:
  case GRID_MODULE_VSN1L_RevA:
  case GRID_MODULE_VSN1R_RevA:
  case GRID_MODULE_VSN2_RevA:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_is_rev_h(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_PO16_RevH:
  case GRID_MODULE_PO16_CD_RevH:
  case GRID_MODULE_PO16_RevI:
  case GRID_MODULE_PO16_CD_RevI:
  case GRID_MODULE_BU16_RevH:
  case GRID_MODULE_BU16_RevI:
  case GRID_MODULE_PBF4_RevH:
  case GRID_MODULE_PBF4_CD_RevH:
  case GRID_MODULE_EN16_RevH:
  case GRID_MODULE_EN16_ND_RevH:
  case GRID_MODULE_EF44_RevH:
  case GRID_MODULE_EF44_ND_RevH:
  case GRID_MODULE_OCTV_RevH:
  case GRID_MODULE_OCTV_ND_RevH:
  case GRID_MODULE_TEK2_RevH:
  case GRID_MODULE_VSN1L_RevH:
  case GRID_MODULE_VSN1R_RevH:
  case GRID_MODULE_VSN2_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_encoder_is_detent(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_EF44_RevA:
  case GRID_MODULE_EF44_RevD:
  case GRID_MODULE_EF44_RevH:
  case GRID_MODULE_EF44_RevI:
  case GRID_MODULE_EN16_RevA:
  case GRID_MODULE_EN16_RevD:
  case GRID_MODULE_EN16_RevH:
  case GRID_MODULE_OCTV_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_encoder_dir(struct grid_sys_model* sys) { return grid_hwcfg_module_is_rev_h(sys) ? -1 : 1; }

int grid_hwcfg_module_has_lcd0(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_TEK1_RevA:
  case GRID_MODULE_VSN1L_RevA:
  case GRID_MODULE_VSN1L_RevB:
  case GRID_MODULE_VSN1L_RevH:
  case GRID_MODULE_VSN2_RevA:
  case GRID_MODULE_VSN2_RevB:
  case GRID_MODULE_VSN2_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_has_lcd1(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_VSN1R_RevA:
  case GRID_MODULE_VSN1R_RevB:
  case GRID_MODULE_VSN1R_RevH:
  case GRID_MODULE_VSN2_RevA:
  case GRID_MODULE_VSN2_RevB:
  case GRID_MODULE_VSN2_RevH:
    return 1;
  default:
    return 0;
  }
}

int grid_hwcfg_module_has_lcd(struct grid_sys_model* sys) { return grid_hwcfg_module_has_lcd0(sys) || grid_hwcfg_module_has_lcd1(sys); }

int grid_hwcfg_module_is_po16_reverse_polarity(struct grid_sys_model* sys) {

  switch (grid_sys_get_hwcfg(sys)) {
  case GRID_MODULE_PO16_RevC:
    return 1;
  default:
    return 0;
  }
}
