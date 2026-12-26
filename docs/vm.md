# Virtual Memory

PnutOS uses Sv39 address translation and runs the kernel in the higher half of the virtual address space.

## Configuration

- Address translation mode: Sv39
- Virtual address width: 39 bits
- Kernel space start address: `0xFFFFFFC000000000`
- Kernel virtual offset: `0xFFFFFFBF80000000`
- Heap virtual start address: `0xFFFFFFC800000000`
- Heap virtual end address: `0xFFFFFFD000000000` (exclusive)
- MMIO virtual base address: `0xFFFFFFE000000000`

## Virtual Address Space Layout

Sv39 provides a 39-bit virtual address space. Bits 63–39 of a virtual address must be equal to bit 38, resulting in two separate 256 GiB address ranges.

PnutOS reserves the lower half for user space and the higher half for kernel space.

Within kernel space, the lowest 64 GiB is reserved for RAM mappings and the upper 128 GiB for MMIO mappings. The remaining 64 GiB is reserved for future use.

Within the RAM region, the lower 32 GiB is reserved for direct mappings and the upper 32 GiB for the kernel heap.

```text
0xFFFFFFFFFFFFFFFF  +------------------------+       --+
                    |      MMIO Region       |         |
                    |        128 GiB         |         |
0xFFFFFFE000000000  +------------------------+         |
                    |        Reserved        |         |
                    |         64 GiB         |         |
0xFFFFFFD000000000  +------------------------+  --+    +-- Kernel Space
                    |      Heap Region       |    |    |    (256 GiB)
                    |         32 GiB         |    |    |
0xFFFFFFC800000000  +------------------------+    +----+-- RAM Region
                    |  Direct-mapped Region  |    |    |    (64 GiB)
                    |         32 GiB         |    |    |
0xFFFFFFC000000000  +------------------------+  --+  --+
                    |                        |
                    |   Non-canonical Gap    |
                    |                        |
0x0000003FFFFFFFFF  +------------------------+
                    |                        |
                    |       User Space       |
                    |        256 GiB         |
                    |                        |
0x0000000000000000  +------------------------+
```

## Kernel Mappings

The kernel maps RAM and MMIO into separate regions of the higher-half virtual address space.

### Direct-mapped RAM Mappings

The kernel image, kernel stack, and physical page allocator are mapped into the direct-mapped region of kernel space.

The direct-mapped virtual address of a physical RAM address is calculated using:

```text
VA = PA + KERNEL_VIRT_OFFSET
```

The following table lists the direct-mapped RAM regions and their permissions.

| Region | Permissions |
|---|---|
| `.text` | Read, Execute |
| `.rodata` | Read |
| `.data` | Read, Write |
| `.bss` | Read, Write |
| Kernel stack | Read, Write |
| Page allocator | Read, Write |

The machine-mode region is left unmapped because M-mode accesses memory using physical addresses without address translation.

The guard page immediately below the kernel stack is intentionally left unmapped to detect stack overflows. Accessing the guard page causes a page fault.

### Heap Mappings

TODO

### MMIO Mappings

MMIO regions used by the kernel are mapped into the MMIO region of kernel space.

The virtual address of a physical MMIO address is calculated using:

```text
VA = MMIO_VIRT_BASE + PA
```

The following table lists the mapped MMIO regions and their permissions.

| Region | Permissions |
|---|---|
| UART | Read, Write |
| PLIC | Read, Write |
| Finisher | Read, Write |

MMIO region boundaries are not necessarily page-aligned. Before mapping, the start address is rounded down and the end address is rounded up to page boundaries.

### Superpage Alignment

Both the kernel virtual offset and the MMIO virtual base address are multiples of 1 GiB.

Therefore, for direct-mapped RAM and MMIO mappings, a physical address and its corresponding higher-half virtual address have the same alignment for every Sv39 page size (4 KiB, 2 MiB, and 1 GiB), allowing superpage mappings where alignment and size requirements are met.

The kernel automatically selects the largest suitable page size for each of these mappings.

## Higher-half Transition

The kernel initially executes in Bare mode and constructs the page tables before enabling Sv39 address translation.

### Temporary Identity Mappings

Enabling address translation does not change the addresses stored in registers or memory. For example, the PC, stack pointer, and pointers initialized during early boot still contain physical addresses.

If only higher-half mappings were present, these addresses would be interpreted as virtual addresses without corresponding mappings, resulting in page faults when accessed.

To allow execution to continue after address translation is enabled, the kernel creates temporary identity mappings, where virtual and physical addresses have the same value, alongside higher-half mappings.

Temporary identity mappings are created only for the regions needed during the higher-half transition.

```text
Virtual Address                 Physical Address

Identity-mapped address  ----+
                             +--> Physical address
Higher-half address      ----+
```

Both mappings provide access to the same physical memory.

### Enabling Address Translation

The kernel enables Sv39 address translation by writing a value containing the translation mode and the physical page number of the root page table to `satp`.

Execution initially continues through the temporary identity mappings.

### Transitioning to the Higher Half

The kernel rebases the trap vector base address in `stvec` and the stack pointer (`sp`) to their corresponding higher-half virtual addresses.

It then jumps to the higher-half virtual address of `kernel_init()`, updating the PC to that address. The remaining kernel initialization takes place in the higher half.

### Rebasing Stored Addresses

Mapping the kernel into the higher half does not change the values already stored in memory. Pointers initialized during early boot still hold physical addresses, so those needed after the transition must be rebased.

For example, each free page in the page allocator's free list contains a pointer to the next free page. Mapping these pages into the higher half does not change the addresses stored in these pointers. The free list head pointer and the next pointers stored in the free pages must be rebased to their corresponding higher-half virtual addresses.

In addition to pointers, some variables initialized during early boot need to be updated to accommodate the transition to the higher half. For example, the UART base address, initially set to its physical address, must be updated to its corresponding higher-half virtual address.

### Removing Identity Mappings

Once execution has transitioned to the higher half and all necessary stored addresses have been rebased, the temporary identity mappings are removed.

An `sfence.vma` instruction is executed to synchronize address translation with the updated page tables.

The kernel now runs entirely in the higher-half virtual address space when in S-mode.

## Software Interface

```c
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
```

- `paddr_to_direct_vaddr()` - converts a physical RAM address to its corresponding direct-mapped virtual address; in Bare mode, returns the input address unchanged
- `direct_vaddr_to_paddr()` - converts a direct-mapped virtual address to its corresponding physical RAM address; in Bare mode, returns the input address unchanged
- `vm_init()` - constructs the kernel page tables with temporary identity mappings and higher-half mappings, and returns the value to be written to `satp`
- `vm_enter_higher_half()` - assembly routine that enables address translation and transitions execution to the higher half
- `vm_enable_kernel_virt_offset()` - enables the use of the kernel virtual offset for direct-mapped RAM address conversions
- `vm_rebase()` - rebases the kernel root page table pointer to its corresponding higher-half virtual address
- `vm_remove_identity_mappings()` - removes the temporary identity mappings
- `vm_map_kernel()` - maps a kernel virtual page to a physical page with read and write permissions
- `vm_unmap_kernel()` - removes a kernel page mapping
- `vm_translate_kernel()` - translates a kernel virtual address to a physical address
