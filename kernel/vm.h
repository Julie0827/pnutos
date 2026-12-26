#pragma once

#include "dtb.h"

#include <stdint.h>

uintptr_t paddr_to_direct_vaddr(uintptr_t paddr);
uintptr_t direct_vaddr_to_paddr(uintptr_t vaddr);

uint64_t vm_init(const struct dtb_info *info);

[[noreturn]] void vm_enter_higher_half(uint64_t satp);

void vm_enable_kernel_virt_offset();
void vm_rebase();

void vm_remove_identity_mappings(const struct dtb_info *info);

bool vm_map_kernel(uintptr_t vaddr, uintptr_t paddr);
bool vm_unmap_kernel(uintptr_t vaddr);
bool vm_translate_kernel(uintptr_t vaddr, uintptr_t *paddr);
