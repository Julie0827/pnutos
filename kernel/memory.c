#include "memory.h"

struct memory_info {
  uint64_t base;
  uint64_t size;
};

static struct memory_info memory;

void memory_init(uint64_t base, uint64_t size) {
  memory.base = base;
  memory.size = size;
}

uint64_t memory_get_base() {
  return memory.base;
}

uint64_t memory_get_end() {
  return memory.base + memory.size;
}
