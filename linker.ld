OUTPUT_ARCH(riscv)
ENTRY(_start)

PAGE_SIZE = 0x1000;
STACK_SIZE = 4 * PAGE_SIZE;

SECTIONS {
    . = 0x80000000;

    kernel_start = .;

    .text : {
        text_start = .;
        *(.text .text.*)
        . = ALIGN(PAGE_SIZE);
        text_end = .;
    }

    .rodata : {
        rodata_start = .;
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
        . = ALIGN(PAGE_SIZE);
        rodata_end = .;
    }

    .data : {
        data_start = .;
        *(.data .data.*)
        *(.sdata .sdata.*)
        . = ALIGN(PAGE_SIZE);
        data_end = .;
    }

    .bss : {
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

    .stack : {
        stack_bottom = .;
        . += STACK_SIZE;
        stack_top = .;
    }
}
