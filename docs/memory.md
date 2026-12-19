# Memory

The RAM base address and size are discovered from the DTB during boot. The linker script defines the boundaries of the machine-mode region, kernel image, guard page, and stack, and exposes them as linker symbols. The physical page allocator determines its bitmap and page pool boundaries during initialization.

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

- Kernel image
  - `.text` section
  - `.rodata` section
  - `.data` section
  - `.bss` section
- Stack
- Physical page allocator
  - Bitmap
  - Page pool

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
kernel:           0x0000000080002000 - 0x000000008000a000 (    32 KiB)
  .text:          0x0000000080002000 - 0x0000000080008000 (    24 KiB)
  .rodata:        0x0000000080008000 - 0x0000000080009000 (     4 KiB)
  .data:          0x0000000080009000 - 0x0000000080009000 (     0 KiB)
  .bss:           0x0000000080009000 - 0x000000008000a000 (     4 KiB)
guard:            0x000000008000a000 - 0x000000008000b000 (     4 KiB)
stack:            0x000000008000b000 - 0x000000008000f000 (    16 KiB)
page allocator:   0x000000008000f000 - 0x0000000088000000 (131012 KiB)
  bitmap:         0x000000008000f000 - 0x0000000080010000 (     4 KiB)
  page pool:      0x0000000080010000 - 0x0000000088000000 (131008 KiB)
==========================[ Virtual Memory ]===========================
kernel:           0xffffffc000000000 - 0xffffffc000008000 (    32 KiB)
  .text:          0xffffffc000000000 - 0xffffffc000006000 (    24 KiB)
  .rodata:        0xffffffc000006000 - 0xffffffc000007000 (     4 KiB)
  .data:          0xffffffc000007000 - 0xffffffc000007000 (     0 KiB)
  .bss:           0xffffffc000007000 - 0xffffffc000008000 (     4 KiB)
stack:            0xffffffc000009000 - 0xffffffc00000d000 (    16 KiB)
page allocator:   0xffffffc00000d000 - 0xffffffc007ffe000 (131012 KiB)
  bitmap:         0xffffffc00000d000 - 0xffffffc00000e000 (     4 KiB)
  page pool:      0xffffffc00000e000 - 0xffffffc007ffe000 (131008 KiB)
```
