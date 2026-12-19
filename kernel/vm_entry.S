#include "vm_layout.h"

.section .text
.global vm_enter_higher_half

vm_enter_higher_half:
    sfence.vma zero, zero
    csrw satp, a0

    li t0, KERNEL_VIRT_BASE
    la t1, kernel_start
    sub t0, t0, t1

    csrr t1, stvec
    add t1, t1, t0
    csrw stvec, t1

    add sp, sp, t0

    la t1, kernel_init
    add t1, t1, t0

    mv a0, t0
    jr t1
