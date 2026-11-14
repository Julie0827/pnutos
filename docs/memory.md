# Memory

The RAM base address and size are discovered from the DTB during boot. Kernel, guard page, and stack boundaries are defined by linker symbols. The physical page allocator determines its bitmap and page pool boundaries during initialization.

## Memory Regions

- RAM
- Kernel image
  - `.text` section
  - `.rodata` section
  - `.data` section
  - `.bss` section
- Guard page
- Stack
- Physical page allocator
  - Bitmap
  - Allocatable page pool

## Software Interface

### `memory.h`

```c
void memory_init(uint64_t base, uint64_t size);

uint64_t memory_get_base();
uint64_t memory_get_end();
```

- `memory_init()` - initializes the RAM information
- `memory_get_base()` - returns the base address of RAM
- `memory_get_end()` - returns the end address of RAM

### `memory_info.h`

```c
void memory_print_info();
```

- `memory_print_info()` - prints memory region ranges and sizes

## Output

Example:

```text
ram:        0x80000000 - 0x88000000 (   128 MiB)
kernel:     0x80000000 - 0x80007000 (    28 KiB)
  .text:    0x80000000 - 0x80005000 (    20 KiB)
  .rodata:  0x80005000 - 0x80006000 (     4 KiB)
  .data:    0x80006000 - 0x80006000 (     0 KiB)
  .bss:     0x80006000 - 0x80007000 (     4 KiB)
guard:      0x80007000 - 0x80008000 (     4 KiB)
stack:      0x80008000 - 0x8000c000 (    16 KiB)
page alloc: 0x8000c000 - 0x88000000 (131024 KiB)
  bitmap:   0x8000c000 - 0x8000d000 (     4 KiB)
  pages:    0x8000d000 - 0x88000000 (131020 KiB)
```
