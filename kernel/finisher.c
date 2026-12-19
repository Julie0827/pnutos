#include "finisher.h"
#include "cpu.h"

#define FINISHER_EXIT_SUCCESS 0x5555

static uintptr_t finisher_base;

void finisher_init(uintptr_t base) {
  finisher_base = base;
}

[[noreturn]] void finisher_exit() {
  *(volatile uint32_t *)finisher_base = FINISHER_EXIT_SUCCESS;

  cpu_halt();
}
