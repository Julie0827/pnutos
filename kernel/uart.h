#pragma once

#include <stdint.h>

void uart_init(uintptr_t base);
void uart_set_base(uintptr_t base);
void uart_enable_rx_interrupt();
void uart_handle_interrupt();

void uart_putchar(char c);
void uart_puts(const char *s);
char uart_getchar();
