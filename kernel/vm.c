#include "vm.h"
#include "align.h"
#include "linker.h"
#include "memory_layout.h"
#include "page.h"
#include "page_table.h"
#include "panic.h"

#include <stddef.h>

#define SATP_MODE_SV39 8ULL
#define SATP_MODE_SHIFT 60

#define VM_KERNEL_RW (PTE_R | PTE_W | PTE_A | PTE_D)

static uintptr_t kernel_virt_offset; // zero in Bare mode
static page_table_t *kernel_root;

static inline void tlb_flush_page(uintptr_t vaddr) {
  __asm__ volatile("sfence.vma %0, zero" : : "r"(vaddr) : "memory");
}

static inline void tlb_flush_all() {
  __asm__ volatile("sfence.vma zero, zero" : : : "memory");
}

uintptr_t paddr_to_direct_vaddr(uintptr_t paddr) {
  return paddr + kernel_virt_offset;
}

uintptr_t direct_vaddr_to_paddr(uintptr_t vaddr) {
  return vaddr - kernel_virt_offset;
}

static void vm_identity_map(page_table_t *root, uintptr_t start, uintptr_t end, pte_t flags) {
  if (end < start) panic("Invalid mapping range");

  if (!page_table_map_range_auto(root, start, start, end - start, flags))
    panic("Failed to create identity mapping");
}

static void vm_higher_half_map_ram(page_table_t *root, uintptr_t start, uintptr_t end,
                                   pte_t flags) {
  if (end < start) panic("Invalid mapping range");

  if (start < (uintptr_t)kernel_start || end > HEAP_VIRT_START - KERNEL_VIRT_OFFSET)
    panic("Higher-half RAM mapping out of bounds");

  uintptr_t vaddr = start + KERNEL_VIRT_OFFSET;

  if (!page_table_map_range_auto(root, vaddr, start, end - start, flags))
    panic("Failed to create higher-half RAM mapping");
}

static void vm_dual_map_ram(page_table_t *root, uintptr_t start, uintptr_t end, pte_t flags) {
  vm_identity_map(root, start, end, flags);
  vm_higher_half_map_ram(root, start, end, flags);
}

static void vm_higher_half_map_mmio(page_table_t *root, uintptr_t start, uintptr_t end) {
  if (end < start) panic("Invalid mapping range");
  if (end > KERNEL_SPACE_END - MMIO_VIRT_BASE + 1) panic("Higher-half MMIO mapping out of bounds");

  uintptr_t vaddr = MMIO_VIRT_BASE + start;

  if (!page_table_map_range_auto(root, vaddr, start, end - start, VM_KERNEL_RW))
    panic("Failed to create higher-half MMIO mapping");
}

static void vm_map_mmio(page_table_t *root, uintptr_t base, size_t size, bool identity_map) {
  if (!size) panic("Invalid MMIO region size");
  if (size > UINTPTR_MAX - base) panic("MMIO region address overflow");
  if (align_up_addr_overflows(base + size, PAGE_SIZE)) panic("MMIO region alignment overflow");

  uintptr_t start = align_down_addr(base, PAGE_SIZE);
  uintptr_t end = align_up_addr(base + size, PAGE_SIZE);

  if (identity_map) vm_identity_map(root, start, end, VM_KERNEL_RW);

  vm_higher_half_map_mmio(root, start, end);
}

uint64_t vm_init(const struct dtb_info *info) {
  kernel_root = page_table_alloc();

  if (!kernel_root) panic("Failed to allocate kernel root page table");

  vm_dual_map_ram(kernel_root, (uintptr_t)text_start, (uintptr_t)text_end, PTE_R | PTE_X | PTE_A);
  vm_dual_map_ram(kernel_root, (uintptr_t)rodata_start, (uintptr_t)rodata_end, PTE_R | PTE_A);
  vm_dual_map_ram(kernel_root, (uintptr_t)data_start, (uintptr_t)data_end, VM_KERNEL_RW);
  vm_dual_map_ram(kernel_root, (uintptr_t)bss_start, (uintptr_t)bss_end, VM_KERNEL_RW);
  vm_dual_map_ram(kernel_root, (uintptr_t)stack_bottom, (uintptr_t)stack_top, VM_KERNEL_RW);
  vm_dual_map_ram(kernel_root, page_get_bitmap_start(), page_get_pool_end(), VM_KERNEL_RW);

  vm_map_mmio(kernel_root, info->uart.base, info->uart.size, true);
  vm_map_mmio(kernel_root, info->plic.base, info->plic.size, false);
  vm_map_mmio(kernel_root, info->finisher.base, info->finisher.size, false);

  return (SATP_MODE_SV39 << SATP_MODE_SHIFT) | paddr_to_ppn((uintptr_t)kernel_root);
}

void vm_enable_kernel_virt_offset() {
  kernel_virt_offset = KERNEL_VIRT_OFFSET;
}

void vm_rebase() {
  kernel_root = (page_table_t *)paddr_to_direct_vaddr((uintptr_t)kernel_root);
}

static void vm_identity_unmap(page_table_t *root, uintptr_t start, uintptr_t end) {
  if (end < start) panic("Invalid unmapping range");

  if (!page_table_unmap_range(root, start, end - start)) panic("Failed to remove identity mapping");
}

void vm_remove_identity_mappings(const struct dtb_info *info) {
  vm_identity_unmap(kernel_root, linker_paddr(text_start), linker_paddr(text_end));
  vm_identity_unmap(kernel_root, linker_paddr(rodata_start), linker_paddr(rodata_end));
  vm_identity_unmap(kernel_root, linker_paddr(data_start), linker_paddr(data_end));
  vm_identity_unmap(kernel_root, linker_paddr(bss_start), linker_paddr(bss_end));
  vm_identity_unmap(kernel_root, linker_paddr(stack_bottom), linker_paddr(stack_top));
  vm_identity_unmap(kernel_root, page_get_bitmap_start(), page_get_pool_end());

  vm_identity_unmap(kernel_root, align_down_addr(info->uart.base, PAGE_SIZE),
                    align_up_addr(info->uart.base + info->uart.size, PAGE_SIZE));

  tlb_flush_all();
}

bool vm_map_kernel(uintptr_t vaddr, uintptr_t paddr) {
  if (!page_table_map(kernel_root, vaddr, paddr, 0, VM_KERNEL_RW)) return false;

  tlb_flush_all(); // TODO: Selective TLB flushing

  return true;
}

bool vm_unmap_kernel(uintptr_t vaddr) {
  if (!page_table_unmap(kernel_root, vaddr)) return false;

  tlb_flush_all(); // TODO: Selective TLB flushing

  return true;
}

bool vm_translate_kernel(uintptr_t vaddr, uintptr_t *paddr) {
  return page_table_translate(kernel_root, vaddr, paddr);
}
