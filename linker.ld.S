#include "memory_layout.h"
#include "page.h"

OUTPUT_ARCH(riscv)
ENTRY(_start)

MACHINE_STACK_SIZE = PAGE_SIZE;
STACK_SIZE = 4 * PAGE_SIZE;

SECTIONS {
    . = PHYS_BASE;

    machine_start = .;

    .machine.text : {
        machine_text_start = .;
        *(.machine.text .machine.text.*)
        . = ALIGN(PAGE_SIZE);
        machine_text_end = .;
    }

    .machine.stack : {
        machine_stack_bottom = .;
        . += MACHINE_STACK_SIZE;
        machine_stack_top = .;
    }

    machine_end = .;

    . = . + KERNEL_VIRT_OFFSET;

    kernel_start = .;

    .text : AT(ADDR(.text) - KERNEL_VIRT_OFFSET) {
        text_start = .;
        *(.text .text.*)
        . = ALIGN(PAGE_SIZE);
        text_end = .;
    }

    .rodata : AT(ADDR(.rodata) - KERNEL_VIRT_OFFSET) {
        rodata_start = .;
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)

        . = ALIGN(8);
        machine_layout = .;
        QUAD(machine_start)
        QUAD(machine_end)
        QUAD(machine_text_start)
        QUAD(machine_text_end)
        QUAD(machine_stack_bottom)
        QUAD(machine_stack_top)

        . = ALIGN(PAGE_SIZE);
        rodata_end = .;
    }

    .data : AT(ADDR(.data) - KERNEL_VIRT_OFFSET) {
        data_start = .;
        *(.data .data.*)
        *(.sdata .sdata.*)
        . = ALIGN(PAGE_SIZE);
        data_end = .;
    }

    .bss : AT(ADDR(.bss) - KERNEL_VIRT_OFFSET) {
        bss_start = .;
        *(.bss .bss.*)
        *(.sbss .sbss.*)
        *(COMMON)
        . = ALIGN(PAGE_SIZE);
        bss_end = .;
    }

    kernel_end = .;

    guard_start = .;
    . += PAGE_SIZE;
    guard_end = .;

    .stack : AT(ADDR(.stack) - KERNEL_VIRT_OFFSET) {
        stack_bottom = .;
        . += STACK_SIZE;
        stack_top = .;
    }

    stack_top_phys = stack_top - KERNEL_VIRT_OFFSET;
    supervisor_entry_phys = supervisor_entry - KERNEL_VIRT_OFFSET;
}
