#include <stdint.h>

#include "hardware/structs/scb.h"

// This bootloader stub jumps to APP_START, when no bootloader is present
// Expected bootloader size is 32K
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
