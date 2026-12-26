#include "memory_info.h"
#include "array.h"
#include "banner.h"
#include "kprintf.h"
#include "linker.h"
#include "memory.h"
#include "memory_layout.h"
#include "minmax.h"
#include "page.h"
#include "string.h"
#include "units.h"
#include "vm.h"

#include <stddef.h>
#include <stdint.h>

#define MEMORY_LABEL_WIDTH 17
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

  kprintf("%*s%s:%*s %018p - %018p (%*lu %s)\n", indent, "", region->name, pad, "",
          (void *)region->start, (void *)region->end, max_digits, (unsigned long)region->size.val,
          region->size.unit);
}

static void memory_print_regions(struct memory_region *regions, size_t count) {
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

static void memory_print_phys_info() {
  struct memory_region regions[] = {
      {"ram", (uintptr_t)memory_get_base(), (uintptr_t)memory_get_end(), {}, 0},
      {"machine", machine_layout.start, machine_layout.end, {}, 0},
      {".machine.text", machine_layout.text_start, machine_layout.text_end, {}, 1},
      {".machine.stack", machine_layout.stack_bottom, machine_layout.stack_top, {}, 1},
      {"kernel", linker_paddr(kernel_start), linker_paddr(kernel_end), {}, 0},
      {".text", linker_paddr(text_start), linker_paddr(text_end), {}, 1},
      {".rodata", linker_paddr(rodata_start), linker_paddr(rodata_end), {}, 1},
      {".data", linker_paddr(data_start), linker_paddr(data_end), {}, 1},
      {".bss", linker_paddr(bss_start), linker_paddr(bss_end), {}, 1},
      {"guard", linker_paddr(guard_start), linker_paddr(guard_end), {}, 0},
      {"stack", linker_paddr(stack_bottom), linker_paddr(stack_top), {}, 0},
      {"page allocator", page_get_bitmap_start(), page_get_pool_end(), {}, 0},
      {"bitmap", page_get_bitmap_start(), page_get_pool_start(), {}, 1},
      {"page pool", page_get_pool_start(), page_get_pool_end(), {}, 1},
  };

  memory_print_regions(regions, ARRAY_SIZE(regions));
}

static void memory_print_virt_info() {
  uintptr_t bitmap_start = paddr_to_direct_vaddr(page_get_bitmap_start());
  uintptr_t pool_start = paddr_to_direct_vaddr(page_get_pool_start());
  uintptr_t pool_end = paddr_to_direct_vaddr(page_get_pool_end());

  struct memory_region regions[] = {
      {"kernel", (uintptr_t)kernel_start, (uintptr_t)kernel_end, {}, 0},
      {".text", (uintptr_t)text_start, (uintptr_t)text_end, {}, 1},
      {".rodata", (uintptr_t)rodata_start, (uintptr_t)rodata_end, {}, 1},
      {".data", (uintptr_t)data_start, (uintptr_t)data_end, {}, 1},
      {".bss", (uintptr_t)bss_start, (uintptr_t)bss_end, {}, 1},
      {"stack", (uintptr_t)stack_bottom, (uintptr_t)stack_top, {}, 0},
      {"page allocator", bitmap_start, pool_end, {}, 0},
      {"bitmap", bitmap_start, pool_start, {}, 1},
      {"page pool", pool_start, pool_end, {}, 1},
      {"heap", HEAP_VIRT_START, HEAP_VIRT_END, {}, 0},
  };

  memory_print_regions(regions, ARRAY_SIZE(regions));
}

void memory_print_info() {
  banner_section("Physical Memory");
  memory_print_phys_info();

  banner_section("Virtual Memory");
  memory_print_virt_info();
}
