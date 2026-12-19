#pragma once

#include <stdint.h>

struct dtb_region {
  uint64_t base;
  uint64_t size;
};

struct dtb_info {
  struct dtb_region memory;
  struct dtb_region uart;
  struct dtb_region plic;
  struct dtb_region finisher;
  uint32_t timebase_frequency;
};

struct dtb_info dtb_parse(const void *dtb);
