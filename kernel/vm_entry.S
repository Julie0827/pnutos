#include "memory_layout.h"

.section .text
.global vm_enter_higher_half

vm_enter_higher_half:
    sfence.vma zero, zero
    csrw satp, a0

    li t0, KERNEL_VIRT_OFFSET

    csrr t1, stvec
    add t1, t1, t0
    csrw stvec, t1

    add sp, sp, t0

    la t1, kernel_init
    add t1, t1, t0

    jr t1
