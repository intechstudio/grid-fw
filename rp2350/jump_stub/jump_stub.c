#include <stdint.h>

#include "hardware/structs/scb.h"

// Default-linked at flash's start (0x10000000): the bootrom boots this directly when no tinyuf2-style
// bootloader is present. Its only job is to hand off to the real app at APP_START, same as tinyuf2's own
// board_app_jump() for this port -- so the same grid_rp2350.uf2/.elf boots standalone (behind this stub)
// or behind tinyuf2 (which jumps here itself and never needs this stub at all).
//
// APP_START must match rp2350/main/pico_flash_region.ld's FLASH origin (0x10000000 + 32768).
#define APP_START 0x10008000u

int main(void) {
  const uint32_t* vector = (const uint32_t*)APP_START;

  scb_hw->vtor = APP_START;
  __asm volatile("dsb");
  __asm volatile("isb");
  __asm volatile("msr msp, %0" : : "r"(vector[0]) : "memory");
  ((void (*)(void))vector[1])();

  while (1) {
  }
}
