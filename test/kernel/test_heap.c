#include "align.h"
#include "kernel/heap.h"
#include "kernel/kassert.h"
#include "kernel/memory_layout.h"
#include "kernel/page.h"
#include "kernel/vm.h"
#include "string.h"
#include "test.h"

#include <stddef.h>
#include <stdint.h>

static void test_heap_alloc() {
  enum { COUNT = 10 };

  size_t size = 64;

  uint8_t *blocks[COUNT];

  for (size_t i = 0; i < COUNT; i++) {
    blocks[i] = kmalloc(size);

    KASSERT(blocks[i]);
    KASSERT((uintptr_t)blocks[i] % alignof(max_align_t) == 0);

    for (size_t j = 0; j < i; j++) {
      KASSERT(blocks[i] != blocks[j]);
    }

    memset(blocks[i], i, size);
  }

  for (size_t i = 0; i < COUNT; i++) {
    for (size_t j = 0; j < size; j++) {
      KASSERT(blocks[i][j] == i);
    }

    kfree(blocks[i]);
  }
}

static void test_heap_calloc() {
  size_t count = 10;
  size_t size = 64;

  uint8_t *block = kcalloc(count, size);

  KASSERT(block);
  KASSERT((uintptr_t)block % alignof(max_align_t) == 0);

  size_t total = count * size;

  for (size_t i = 0; i < total; i++) {
    KASSERT(block[i] == 0);
  }

  memset(block, 0xAB, total);

  for (size_t i = 0; i < total; i++) {
    KASSERT(block[i] == 0xAB);
  }

  kfree(block);
}

static void test_heap_free() {
  size_t size = 64;

  uint8_t *block1 = kmalloc(size);
  uint8_t *block2 = kmalloc(size);

  KASSERT(block1);
  KASSERT(block2);

  memset(block2, 0xAB, size);

  kfree(block1);

  uint8_t *block3 = kmalloc(size);

  KASSERT(block3);
  KASSERT((uintptr_t)block3 % alignof(max_align_t) == 0);

  memset(block3, 0xCD, size);

  for (size_t i = 0; i < size; i++) {
    KASSERT(block2[i] == 0xAB);
    KASSERT(block3[i] == 0xCD);
  }

  kfree(block2);
  kfree(block3);
}

static void test_heap_multi_page() {
  enum { COUNT = 16 };

  void *pages[COUNT];

  for (size_t i = 0; i < COUNT; i++) {
    pages[i] = page_alloc();

    KASSERT(pages[i]);
  }

  for (size_t i = 0; i < COUNT; i += 2) {
    page_free(pages[i]);
  }

  size_t size = PAGE_SIZE * 3;

  uint8_t *block = kmalloc(size);

  KASSERT(block);

  uintptr_t vaddr = (uintptr_t)block;

  KASSERT(vaddr % alignof(max_align_t) == 0);
  KASSERT(vaddr >= HEAP_VIRT_START);
  KASSERT(vaddr + size <= HEAP_VIRT_END);

  bool noncontiguous = false;

  uintptr_t prev_paddr;

  KASSERT(vm_translate_kernel(vaddr, &prev_paddr));

  for (size_t i = PAGE_SIZE; i < size; i += PAGE_SIZE) {
    uintptr_t paddr;

    KASSERT(vm_translate_kernel(vaddr + i, &paddr));

    if (paddr != prev_paddr + PAGE_SIZE) noncontiguous = true;

    prev_paddr = paddr;
  }

  KASSERT(noncontiguous);

  size_t pattern_period = 251;

  for (size_t i = 0; i < size; i++) {
    block[i] = i % pattern_period;
  }

  for (size_t i = 0; i < size; i++) {
    KASSERT(block[i] == i % pattern_period);
  }

  kfree(block);

  for (size_t i = 1; i < COUNT; i += 2) {
    page_free(pages[i]);
  }
}

static void test_heap_reclaim() {
  size_t size = PAGE_SIZE * 3;
  size_t initial_free_count = page_free_count();

  void *block = kmalloc(size);

  KASSERT(block);
  KASSERT(page_free_count() < initial_free_count);

  uintptr_t vaddr = (uintptr_t)block;
  uintptr_t paddr;

  for (size_t i = 0; i < size; i += PAGE_SIZE) {
    KASSERT(vm_translate_kernel(vaddr + i, &paddr));
  }

  KASSERT(vm_translate_kernel(vaddr + size - 1, &paddr));

  kfree(block);

  for (size_t i = 0; i < size; i += PAGE_SIZE) {
    KASSERT(!vm_translate_kernel(vaddr + i, &paddr));
  }

  KASSERT(!vm_translate_kernel(vaddr + size - 1, &paddr));
  KASSERT(page_free_count() == initial_free_count);
}

static void test_heap_gap_reuse() {
  size_t size = PAGE_SIZE * 3;

  void *block1 = kmalloc(PAGE_SIZE);
  void *block2 = kmalloc(size);
  void *block3 = kmalloc(PAGE_SIZE);

  KASSERT(block1);
  KASSERT(block2);
  KASSERT(block3);

  uintptr_t vaddr = (uintptr_t)block2;
  uintptr_t start = align_up_addr(vaddr, PAGE_SIZE);
  uintptr_t end = align_down_addr(vaddr + size, PAGE_SIZE);
  uintptr_t paddr;

  KASSERT(start < end);

  for (uintptr_t va = start; va < end; va += PAGE_SIZE) {
    KASSERT(vm_translate_kernel(va, &paddr));
  }

  kfree(block2);

  for (uintptr_t va = start; va < end; va += PAGE_SIZE) {
    KASSERT(!vm_translate_kernel(va, &paddr));
  }

  void *block4 = kmalloc(size);

  KASSERT(block4);
  KASSERT(vaddr == (uintptr_t)block4);

  for (uintptr_t va = start; va < end; va += PAGE_SIZE) {
    KASSERT(vm_translate_kernel(va, &paddr));
  }

  kfree(block1);
  kfree(block3);
  kfree(block4);
}

static void test_heap_gap_merge() {
  size_t size = PAGE_SIZE * 3;

  void *block1 = kmalloc(PAGE_SIZE);
  void *block2 = kmalloc(size);
  void *block3 = kmalloc(size);
  void *block4 = kmalloc(PAGE_SIZE);

  KASSERT(block1);
  KASSERT(block2);
  KASSERT(block3);
  KASSERT(block4);

  uintptr_t block2_vaddr = (uintptr_t)block2;
  uintptr_t block3_vaddr = (uintptr_t)block3;

  uintptr_t start = align_up_addr(block2_vaddr, PAGE_SIZE);
  uintptr_t end = align_down_addr(block3_vaddr + size, PAGE_SIZE);
  uintptr_t paddr;

  KASSERT(start < end);

  for (uintptr_t va = start; va < end; va += PAGE_SIZE) {
    KASSERT(vm_translate_kernel(va, &paddr));
  }

  kfree(block2);
  kfree(block3);

  for (uintptr_t va = start; va < end; va += PAGE_SIZE) {
    KASSERT(!vm_translate_kernel(va, &paddr));
  }

  void *block5 = kmalloc(size * 2);

  KASSERT(block5);
  KASSERT((uintptr_t)block5 == block2_vaddr);

  for (uintptr_t va = start; va < end; va += PAGE_SIZE) {
    KASSERT(vm_translate_kernel(va, &paddr));
  }

  kfree(block1);
  kfree(block4);
  kfree(block5);
}

static void test_heap_shrink() {
  size_t size = PAGE_SIZE * 3;

  void *block1 = kmalloc(PAGE_SIZE);

  KASSERT(block1);

  size_t free_count = page_free_count();

  void *block2 = kmalloc(size);
  void *block3 = kmalloc(size);

  KASSERT(block2);
  KASSERT(block3);

  kfree(block2);
  kfree(block3);

  KASSERT(page_free_count() == free_count);

  kfree(block1);
}

static void test_heap_stress() {
  enum { COUNT = 10 };

  size_t size = 2048;
  size_t iterations = 10000;

  void *blocks[COUNT];

  for (size_t i = 0; i < iterations; i++) {
    for (size_t j = 0; j < COUNT; j++) {
      blocks[j] = kmalloc(size);

      KASSERT(blocks[j]);
    }

    for (size_t j = 0; j < COUNT; j++) {
      kfree(blocks[j]);
    }
  }
}

void test_heap() {
  size_t initial_free_count = page_free_count();

  test_heap_alloc();
  test_heap_calloc();
  test_heap_free();
  test_heap_multi_page();
  test_heap_reclaim();
  test_heap_gap_reuse();
  test_heap_gap_merge();
  test_heap_shrink();
  test_heap_stress();

  KASSERT(page_free_count() == initial_free_count);
}
