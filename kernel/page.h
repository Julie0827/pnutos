#pragma once

#define PAGE_SIZE 0x1000

#ifndef __ASSEMBLER__

#include <stddef.h>
#include <stdint.h>

void page_init();

void *page_alloc();
void page_free(void *ptr);

void page_rebase();

uintptr_t page_get_bitmap_start();
uintptr_t page_get_pool_start();
uintptr_t page_get_pool_end();

size_t page_free_count();

#endif
