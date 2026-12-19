#pragma once

#include <stdint.h>

void finisher_init(uintptr_t base);

[[noreturn]] void finisher_exit();
