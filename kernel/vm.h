#pragma once

#include "dtb.h"

#include <stdint.h>

uintptr_t paddr_to_vaddr(uintptr_t paddr);
uintptr_t vaddr_to_paddr(uintptr_t vaddr);

uint64_t vm_init(const struct dtb_info *info);

[[noreturn]] void vm_enter_higher_half(uint64_t satp);

void vm_set_kernel_virt_offset(uintptr_t offset);
void vm_rebase();

void vm_remove_identity_mappings(const struct dtb_info *info);
