#include "test.h"
#include "kernel/kprintf.h"
#include "kernel/uart.h"

#define PASS_COLOR ANSI_GREEN
#define MANUAL_COLOR ANSI_YELLOW

void test_run(const char *name, void (*test)()) {
  kprintf("[RUN ] %s\n", name);

  test();

  test_pass(name);
}

void test_pass(const char *name) {
  kprintf(PASS_COLOR "[PASS]" ANSI_RESET " %s\n", name);
}

void test_manual(const char *name) {
  kprintf(MANUAL_COLOR "[MANUAL]" ANSI_RESET " %s\n", name);
}

void test_blank_line() {
  uart_putchar('\n');
}
