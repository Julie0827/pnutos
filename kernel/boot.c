#include "dtb.h"
#include "finisher.h"
#include "interrupt.h"
#include "main.h"
#include "memory.h"
#include "page.h"
#include "plic.h"
#include "timer.h"
#include "uart.h"
#include "vm.h"
#include "vm_layout.h"

#include <stdint.h>

static struct dtb_info dtb_info;

[[noreturn]] void kernel_early_init(unsigned long hart_id, const void *dtb) {
  (void)hart_id;

  dtb_info = dtb_parse(dtb);

  uart_init(dtb_info.uart.base);

  uart_puts("PnutOS\n");
  uart_puts("The Tiny but Mighty OS\n");

  memory_init(dtb_info.memory.base, dtb_info.memory.size);
  page_init();

  vm_enter_higher_half(vm_init(&dtb_info));
}

[[noreturn]] void kernel_init(uintptr_t kernel_virt_offset) {
  vm_set_kernel_virt_offset(kernel_virt_offset);

  vm_rebase();
  page_rebase();

  uart_set_base(MMIO_VIRT_BASE + dtb_info.uart.base);

  vm_remove_identity_mappings(&dtb_info);

  finisher_init(MMIO_VIRT_BASE + dtb_info.finisher.base);

  plic_init(MMIO_VIRT_BASE + dtb_info.plic.base);
  interrupt_enable_external();
  uart_enable_rx_interrupt();

  timer_init(dtb_info.timebase_frequency);
  interrupt_enable_timer();

  interrupt_enable();

  kernel_main();
}
