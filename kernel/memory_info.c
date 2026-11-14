#include "memory_info.h"
#include "kprintf.h"
#include "linker.h"
#include "memory.h"
#include "minmax.h"
#include "page.h"
#include "string.h"
#include "units.h"

#include <stdint.h>

#define MEMORY_LABEL_WIDTH 11
#define MEMORY_INDENT 2

struct memory_size {
  uint64_t val;
  const char *unit;
};

struct memory_region {
  const char *name;
  uintptr_t start;
  uintptr_t end;
  struct memory_size size;
  int depth;
};

static struct memory_size memory_format_size(uint64_t size) {
  uint64_t val = size / KIB;
  const char *unit = "KiB";

  if (size >= GIB && size % GIB == 0) {
    val = size / GIB;
    unit = "GiB";
  } else if (size >= MIB && size % MIB == 0) {
    val = size / MIB;
    unit = "MiB";
  }

  return (struct memory_size){val, unit};
}

static int memory_digit_count(uint64_t val) {
  int count = 1;

  while (val >= 10) {
    val /= 10;
    count++;
  }

  return count;
}

static void memory_print_region(const struct memory_region *region, int max_digits) {
  int indent = region->depth * MEMORY_INDENT;
  int pad = MAX(MEMORY_LABEL_WIDTH - indent - (int)strlen(region->name) - 1, 0);

  kprintf("%*s%s:%*s %p - %p (%*lu %s)\n", indent, "", region->name, pad, "", (void *)region->start,
          (void *)region->end, max_digits, (unsigned long)region->size.val, region->size.unit);
}

void memory_print_info() {
  struct memory_region regions[] = {
      {"ram", (uintptr_t)memory_get_base(), (uintptr_t)memory_get_end(), {}, 0},
      {"kernel", (uintptr_t)kernel_start, (uintptr_t)kernel_end, {}, 0},
      {".text", (uintptr_t)text_start, (uintptr_t)text_end, {}, 1},
      {".rodata", (uintptr_t)rodata_start, (uintptr_t)rodata_end, {}, 1},
      {".data", (uintptr_t)data_start, (uintptr_t)data_end, {}, 1},
      {".bss", (uintptr_t)bss_start, (uintptr_t)bss_end, {}, 1},
      {"guard", (uintptr_t)guard_start, (uintptr_t)guard_end, {}, 0},
      {"stack", (uintptr_t)stack_bottom, (uintptr_t)stack_top, {}, 0},
      {"page alloc", page_get_bitmap_start(), page_get_pool_end(), {}, 0},
      {"bitmap", page_get_bitmap_start(), page_get_pool_start(), {}, 1},
      {"pages", page_get_pool_start(), page_get_pool_end(), {}, 1},

  };

  size_t count = sizeof(regions) / sizeof(regions[0]);
  int max_digits = 0;

  for (size_t i = 0; i < count; i++) {
    struct memory_region *region = &regions[i];

    region->size = memory_format_size(region->end - region->start);
    max_digits = MAX(max_digits, memory_digit_count(region->size.val));
  }

  for (size_t i = 0; i < count; i++) {
    memory_print_region(&regions[i], max_digits);
  }
}
