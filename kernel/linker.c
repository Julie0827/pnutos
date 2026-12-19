#include "linker.h"
#include "vm.h"

uintptr_t linker_paddr(const void *symbol) {
  return vaddr_to_paddr((uintptr_t)symbol);
}
