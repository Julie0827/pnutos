#pragma once

#include <stdint.h>

struct machine_layout {
  uintptr_t start;
  uintptr_t end;
  uintptr_t text_start;
  uintptr_t text_end;
  uintptr_t stack_bottom;
  uintptr_t stack_top;
};

extern const struct machine_layout machine_layout;

extern char kernel_start[];
extern char kernel_end[];

extern char text_start[];
extern char text_end[];

extern char rodata_start[];
extern char rodata_end[];

extern char data_start[];
extern char data_end[];

extern char bss_start[];
extern char bss_end[];

extern char guard_start[];
extern char guard_end[];

extern char stack_bottom[];
extern char stack_top[];

uintptr_t linker_paddr(const void *symbol);
