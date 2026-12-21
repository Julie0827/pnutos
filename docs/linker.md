# Linker Script

The linker script defines the memory layout and linker symbols for PnutOS.

## Configuration

- Architecture: RISC-V
- Entry point: `_start`
- Physical base address: `0x80000000`
- Kernel virtual base address: `0xFFFFFFC000000000`
- Page size: 4 KiB
- Machine-mode stack size: 4 KiB
- Kernel stack size: 16 KiB
- Guard page size: 4 KiB

## Memory Layout

```text
Physical Memory             Virtual Memory

+------------------+
| .machine.text    |
+------------------+
| .machine.stack   |
+------------------+        +------------------+
| .text            |        | .text            |
+------------------+        +------------------+
| .rodata          |        | .rodata          |
+------------------+        +------------------+
| .data            |        | .data            |
+------------------+        +------------------+
| .bss             |        | .bss             |
+------------------+        +------------------+
| Guard Page       |        | (unmapped)       |
+------------------+        +------------------+
| .stack           |        | .stack           |
+------------------+        +------------------+
```

## Sections

### Machine-mode Sections

| Section | Description |
| --- | --- |
| `.machine.text` | Machine-mode code |
| `.machine.stack` | Machine-mode stack |

### Kernel Sections

| Section | Description |
| --- | --- |
| `.text` | Executable kernel code |
| `.rodata` | Read-only data |
| `.data` | Initialized writable data |
| `.bss` | Zero-initialized writable data |
| `.stack` | Kernel stack |

### Guard Page

A guard page is reserved between the kernel image and the kernel stack.

## Virtual and Load Memory Addresses

- Virtual Memory Address (VMA) - address where a section is linked to reside
- Load Memory Address (LMA) - address where a section is loaded

Each machine-mode section has the same VMA and LMA.

Each kernel section has a higher-half VMA and a physical LMA. The LMA of each kernel section is calculated using:

```text
LMA = VMA - kernel_virt_offset
```

## Linker Symbols

All memory ranges are start-inclusive and end-exclusive.

### Machine-mode Symbols

The following symbols represent physical addresses.

| Symbol | Description |
| --- | --- |
| `machine_start` | Start of the machine-mode region |
| `machine_end` | End of the machine-mode region |
| `machine_text_start` | Start of the `.machine.text` section |
| `machine_text_end` | End of the `.machine.text` section |
| `machine_stack_bottom` | Bottom of the machine-mode stack |
| `machine_stack_top` | Top of the machine-mode stack |

### Kernel Symbols

The following symbols represent higher-half virtual addresses.

| Symbol | Description |
| --- | --- |
| `kernel_start` | Start of the kernel image |
| `kernel_end` | End of the kernel image |
| `text_start` | Start of the `.text` section |
| `text_end` | End of the `.text` section |
| `rodata_start` | Start of the `.rodata` section |
| `rodata_end` | End of the `.rodata` section |
| `data_start` | Start of the `.data` section |
| `data_end` | End of the `.data` section |
| `bss_start` | Start of the `.bss` section |
| `bss_end` | End of the `.bss` section |
| `guard_start` | Start of the guard page |
| `guard_end` | End of the guard page |
| `stack_bottom` | Bottom of the kernel stack |
| `stack_top` | Top of the kernel stack |

### Address Offset

| Symbol | Description |
| --- | --- |
| `kernel_virt_offset` | Offset between kernel virtual and physical addresses |

### Physical Address Symbols

| Symbol | Description |
| --- | --- |
| `stack_top_phys` | Physical address of the kernel stack top |
| `supervisor_entry_phys` | Physical address of `supervisor_entry` |

## PC-relative Addressing

PnutOS uses PC-relative addressing.

At link time, the offset between a referencing instruction and a symbol is calculated and encoded in the instruction sequence.

```text
Offset = Symbol Address - Instruction Address
```

At runtime, the symbol's address is calculated by adding this offset to the PC.

```text
Runtime Symbol Address = PC + Offset
```

### Kernel Symbol References

The `.text` section and kernel symbols are linked at higher-half virtual addresses.

During early boot, the kernel executes at its load addresses. Since the offsets remain unchanged, PC-relative references to kernel symbols yield physical addresses.

After execution transitions to the higher half, these references yield higher-half virtual addresses.

### Machine-mode Symbol References

The `.machine.text` section and machine-mode symbols are linked at physical addresses.

PC-relative references to machine-mode symbols from `.machine.text` yield physical addresses.

### Cross-region Symbol References

The distance between the machine-mode and kernel regions at link time exceeds the roughly ±2 GiB range of `auipc`-based PC-relative addressing. Therefore:

- Code in `.text` cannot directly reference machine-mode symbols using PC-relative addressing.
- Code in `.machine.text` cannot directly reference kernel symbols using PC-relative addressing.

### Machine-mode Layout Table

To make machine-mode symbol values accessible to the kernel, the linker script stores them in a table named `machine_layout` in the `.rodata` section.

The `machine_layout` symbol has a higher-half virtual address, allowing the kernel to reference it using PC-relative addressing. Each machine-mode symbol value is stored as a 64-bit physical address using `QUAD()`.

The table is exposed to C code as an object of type `struct machine_layout` declared in `linker.h`.

### Physical Address Symbols

To allow machine-mode code to reference specific kernel locations, the linker script defines additional symbols representing their physical addresses:

```ld
stack_top_phys = stack_top - kernel_virt_offset;
supervisor_entry_phys = supervisor_entry - kernel_virt_offset;
```

These symbols are within the PC-relative addressing range of `.machine.text`.
