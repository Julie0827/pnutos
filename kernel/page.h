#pragma once

#include <stddef.h>
#include <stdint.h>

#define PAGE_SIZE 4096

void page_init();

void *page_alloc();
void page_free(void *ptr);

size_t page_free_count();

uintptr_t page_get_bitmap_start();
uintptr_t page_get_pool_start();
uintptr_t page_get_pool_end();
