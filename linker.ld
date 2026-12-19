OUTPUT_ARCH(riscv)
ENTRY(_start)

PAGE_SIZE = 0x1000;
MACHINE_STACK_SIZE = PAGE_SIZE;
STACK_SIZE = 4 * PAGE_SIZE;

KERNEL_VIRT_BASE = 0xFFFFFFC000000000;

SECTIONS {
    . = 0x80000000;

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

    kernel_virt_offset = KERNEL_VIRT_BASE - .;

    . = KERNEL_VIRT_BASE;

    kernel_start = .;

    .text : AT(ADDR(.text) - kernel_virt_offset) {
        text_start = .;
        *(.text .text.*)
        . = ALIGN(PAGE_SIZE);
        text_end = .;
    }

    .rodata : AT(ADDR(.rodata) - kernel_virt_offset) {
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

    .data : AT(ADDR(.data) - kernel_virt_offset) {
        data_start = .;
        *(.data .data.*)
        *(.sdata .sdata.*)
        . = ALIGN(PAGE_SIZE);
        data_end = .;
    }

    .bss : AT(ADDR(.bss) - kernel_virt_offset) {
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

    .stack : AT(ADDR(.stack) - kernel_virt_offset) {
        stack_bottom = .;
        . += STACK_SIZE;
        stack_top = .;
    }

    stack_top_phys = stack_top - kernel_virt_offset;
    supervisor_entry_phys = supervisor_entry - kernel_virt_offset;
}
