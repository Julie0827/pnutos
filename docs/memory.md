# Memory

The RAM base address and size are discovered from the DTB during boot. The linker script defines the boundaries of the machine-mode region, kernel image, guard page, and kernel stack, and exposes them as linker symbols. The physical page allocator determines its bitmap and page pool boundaries during initialization. A dedicated virtual address range is reserved for the kernel heap.

## Memory Regions

### Physical Memory

- RAM
- Machine-mode region
  - `.machine.text` section
  - `.machine.stack` section
- Kernel image
  - `.text` section
  - `.rodata` section
  - `.data` section
  - `.bss` section
- Guard page
- Stack
- Physical page allocator
  - Bitmap
  - Page pool

### Virtual Memory

- Kernel space
  - Kernel image
    - `.text` section
    - `.rodata` section
    - `.data` section
    - `.bss` section
  - Stack
  - Physical page allocator
    - Bitmap
    - Page pool
  - Heap

## Software Interface

### `memory.h`

```c
void memory_init(uint64_t base, uint64_t size);

uint64_t memory_get_base();
uint64_t memory_get_end();
```

- `memory_init()` - initializes the RAM information
- `memory_get_base()` - returns the base address of RAM
- `memory_get_end()` - returns the exclusive end address of RAM

### `memory_info.h`

```c
void memory_print_info();
```

- `memory_print_info()` - prints physical and virtual memory region ranges and sizes

## Output

Example:

```text
==========================[ Physical Memory ]==========================
ram:              0x0000000080000000 - 0x0000000088000000 (   128 MiB)
machine:          0x0000000080000000 - 0x0000000080002000 (     8 KiB)
  .machine.text:  0x0000000080000000 - 0x0000000080001000 (     4 KiB)
  .machine.stack: 0x0000000080001000 - 0x0000000080002000 (     4 KiB)
kernel:           0x0000000080002000 - 0x000000008000c000 (    40 KiB)
  .text:          0x0000000080002000 - 0x0000000080009000 (    28 KiB)
  .rodata:        0x0000000080009000 - 0x000000008000a000 (     4 KiB)
  .data:          0x000000008000a000 - 0x000000008000b000 (     4 KiB)
  .bss:           0x000000008000b000 - 0x000000008000c000 (     4 KiB)
guard:            0x000000008000c000 - 0x000000008000d000 (     4 KiB)
stack:            0x000000008000d000 - 0x0000000080011000 (    16 KiB)
page allocator:   0x0000000080011000 - 0x0000000088000000 (131004 KiB)
  bitmap:         0x0000000080011000 - 0x0000000080012000 (     4 KiB)
  page pool:      0x0000000080012000 - 0x0000000088000000 (131000 KiB)
==========================[ Virtual Memory ]===========================
kernel:           0xffffffc000002000 - 0xffffffc00000c000 (    40 KiB)
  .text:          0xffffffc000002000 - 0xffffffc000009000 (    28 KiB)
  .rodata:        0xffffffc000009000 - 0xffffffc00000a000 (     4 KiB)
  .data:          0xffffffc00000a000 - 0xffffffc00000b000 (     4 KiB)
  .bss:           0xffffffc00000b000 - 0xffffffc00000c000 (     4 KiB)
stack:            0xffffffc00000d000 - 0xffffffc000011000 (    16 KiB)
page allocator:   0xffffffc000011000 - 0xffffffc008000000 (131004 KiB)
  bitmap:         0xffffffc000011000 - 0xffffffc000012000 (     4 KiB)
  page pool:      0xffffffc000012000 - 0xffffffc008000000 (131000 KiB)
heap:             0xffffffc800000000 - 0xffffffd000000000 (    32 GiB)
```
