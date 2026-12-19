#pragma once

#include <stdint.h>

void plic_init(uintptr_t base);
void plic_handle_interrupt();
