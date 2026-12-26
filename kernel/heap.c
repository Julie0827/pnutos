#include "heap.h"
#include "align.h"
#include "kassert.h"
#include "memory_layout.h"
#include "page.h"
#include "page_table.h"
#include "panic.h"
#include "string.h"
#include "vm.h"

#include <stdint.h>

#define HEAP_ALIGNMENT alignof(max_align_t)

struct heap_block {
  size_t size;
  struct heap_block *next;
};

/* Unmapped heap range */
struct heap_gap {
  uintptr_t start;
  uintptr_t end;
  struct heap_gap *next;
};

/* Page header tracking the number of used heap_gap slots */
struct heap_gap_page {
  size_t used;
};

static const size_t metadata_size = sizeof(struct heap_block);
static const size_t min_block_size = metadata_size + HEAP_ALIGNMENT;

static struct heap_block *free_list;
static uintptr_t heap_end = HEAP_VIRT_START;

static struct heap_gap *gap_list;      // List of unmapped heap ranges
static struct heap_gap *free_gap_list; // List of unused heap_gap slots

static uintptr_t heap_block_end(const struct heap_block *block) {
  return (uintptr_t)block + metadata_size + block->size;
}

static struct heap_block *heap_split_block(struct heap_block *block, size_t size) {
  struct heap_block *remaining = (struct heap_block *)((uintptr_t)block + metadata_size + size);

  remaining->size = block->size - size - metadata_size;
  remaining->next = block->next;

  block->size = size;

  return remaining;
}

static void *heap_alloc_block(struct heap_block **link, size_t size) {
  struct heap_block *block = *link;

  if (block->size - size >= min_block_size) *link = heap_split_block(block, size);
  else *link = block->next;

  return block + 1;
}

static void heap_validate_insert(struct heap_block *before, struct heap_block *block,
                                 struct heap_block *after) {
  KASSERT(!before || heap_block_end(before) <= (uintptr_t)block);
  KASSERT(!after || heap_block_end(block) <= (uintptr_t)after);
}

static bool heap_merge_blocks(struct heap_block *b1, struct heap_block *b2) {
  if (heap_block_end(b1) != (uintptr_t)b2) return false;

  b1->size += metadata_size + b2->size;
  b1->next = b2->next;

  return true;
}

static struct heap_block **heap_insert_block(struct heap_block *block) {
  struct heap_block *curr = free_list;
  struct heap_block *prev = NULL;

  struct heap_block **curr_link = &free_list;
  struct heap_block **prev_link = NULL;

  while (curr && (uintptr_t)curr < (uintptr_t)block) {
    prev = curr;
    prev_link = curr_link;

    curr = curr->next;
    curr_link = &prev->next;
  }

  heap_validate_insert(prev, block, curr);

  block->next = curr;
  *curr_link = block;

  if (curr) heap_merge_blocks(block, curr);
  if (prev && heap_merge_blocks(prev, block)) return prev_link;

  return curr_link;
}

static struct heap_gap_page *heap_gap_get_page(const struct heap_gap *gap) {
  return (struct heap_gap_page *)align_down_addr((uintptr_t)gap, PAGE_SIZE);
}

static bool heap_gap_grow() {
  struct heap_gap_page *page = page_alloc();

  if (!page) return false;

  page->used = 0;

  struct heap_gap *gaps = (struct heap_gap *)(page + 1);
  size_t count = (PAGE_SIZE - sizeof(*page)) / sizeof(*gaps);

  for (size_t i = 0; i < count; i++) {
    gaps[i].next = free_gap_list;
    free_gap_list = &gaps[i];
  }

  return true;
}

static struct heap_gap *heap_gap_alloc() {
  if (!free_gap_list && !heap_gap_grow()) return NULL;

  struct heap_gap *gap = free_gap_list;

  free_gap_list = gap->next;

  heap_gap_get_page(gap)->used++;

  return gap;
}

static void heap_gap_free(struct heap_gap *gap) {
  gap->next = free_gap_list;
  free_gap_list = gap;

  struct heap_gap_page *page = heap_gap_get_page(gap);

  KASSERT(page->used > 0);

  page->used--;

  if (page->used) return;

  struct heap_gap **link = &free_gap_list;

  while (*link) {
    if (heap_gap_get_page(*link) == page) *link = (*link)->next;
    else link = &(*link)->next;
  }

  page_free(page);
}

static bool heap_gap_create(struct heap_gap **link, uintptr_t start, uintptr_t end) {
  struct heap_gap *gap = heap_gap_alloc();

  if (!gap) return false;

  gap->start = start;
  gap->end = end;
  gap->next = *link;

  *link = gap;

  return true;
}

static bool heap_gap_insert(uintptr_t start, uintptr_t end) {
  KASSERT(start < end);

  struct heap_gap **link = &gap_list;
  struct heap_gap *prev = NULL;

  while (*link && (*link)->start < start) {
    prev = *link;
    link = &prev->next;
  }

  struct heap_gap *next = *link;

  KASSERT(!prev || prev->end <= start);
  KASSERT(!next || end <= next->start);

  if (prev && prev->end == start) {
    prev->end = end;

    if (next && next->start == end) {
      prev->end = next->end;
      prev->next = next->next;

      heap_gap_free(next);
    }

    return true;
  }

  if (next && next->start == end) {
    next->start = start;

    return true;
  }

  return heap_gap_create(link, start, end);
}

static bool heap_find_available_range(size_t size, uintptr_t *start) {
  struct heap_block *block = free_list;
  struct heap_gap *gap = gap_list;

  *start = 0;

  uintptr_t end = 0;

  while (block || gap) {
    uintptr_t curr_start;
    uintptr_t curr_end;

    if (block && (!gap || (uintptr_t)block < gap->start)) {
      curr_start = (uintptr_t)block;
      curr_end = heap_block_end(block);

      block = block->next;
    } else {
      curr_start = gap->start;
      curr_end = gap->end;

      gap = gap->next;
    }

    KASSERT(end <= curr_start);

    if (end != curr_start) *start = curr_start;

    end = curr_end;

    if (end - *start - metadata_size >= size) return true;
  }

  return false;
}

static bool heap_gap_map_page(struct heap_gap **link) {
  void *page = page_alloc();

  if (!page) return false;

  struct heap_gap *gap = *link;

  uintptr_t vaddr = gap->start;
  uintptr_t paddr = direct_vaddr_to_paddr((uintptr_t)page);

  if (!vm_map_kernel(vaddr, paddr)) {
    page_free(page);

    return false;
  }

  gap->start += PAGE_SIZE;

  if (gap->start == gap->end) {
    *link = gap->next;

    heap_gap_free(gap);
  }

  struct heap_block *block = (struct heap_block *)vaddr;

  block->size = PAGE_SIZE - metadata_size;

  heap_insert_block(block);

  return true;
}

static bool heap_map_range(uintptr_t start, size_t size) {
  uintptr_t end = start + metadata_size + size;

  struct heap_gap **link = &gap_list;

  while (*link && (*link)->end <= start) {
    link = &(*link)->next;
  }

  while (*link && (*link)->start < end) {
    if (!heap_gap_map_page(link)) return false;
  }

  return true;
}

static bool heap_grow() {
  if (HEAP_VIRT_END - heap_end < PAGE_SIZE) return false;

  void *page = page_alloc();

  if (!page) return false;

  uintptr_t paddr = direct_vaddr_to_paddr((uintptr_t)page);

  if (!vm_map_kernel(heap_end, paddr)) {
    page_free(page);

    return false;
  }

  struct heap_block *block = (struct heap_block *)heap_end;

  heap_end += PAGE_SIZE;

  block->size = PAGE_SIZE - metadata_size;

  heap_insert_block(block);

  return true;
}

void *kmalloc(size_t size) {
  if (!size) return NULL;
  if (align_up_size_overflows(size, HEAP_ALIGNMENT)) return NULL;

  size = align_up_size(size, HEAP_ALIGNMENT);

  while (1) {
    struct heap_block **link = &free_list;

    while (*link) {
      if ((*link)->size >= size) return heap_alloc_block(link, size);

      link = &(*link)->next;
    }

    uintptr_t start;

    if (heap_find_available_range(size, &start)) {
      if (!heap_map_range(start, size)) return NULL;
    } else {
      if (!heap_grow()) return NULL;
    }
  }
}

void *kcalloc(size_t count, size_t size) {
  if (!count || !size) return NULL;
  if (size > SIZE_MAX / count) return NULL;

  size_t total = count * size;

  void *ptr = kmalloc(total);

  if (!ptr) return NULL;

  return memset(ptr, 0, total);
}

static bool heap_find_reclaim_range(const struct heap_block *block, uintptr_t *reclaim_start,
                                    uintptr_t *reclaim_end) {
  uintptr_t start = (uintptr_t)block;
  uintptr_t end = heap_block_end(block);

  *reclaim_start = align_up_addr(start, PAGE_SIZE);
  *reclaim_end = align_down_addr(end, PAGE_SIZE);

  if (*reclaim_start >= *reclaim_end) return false;

  size_t leading_size = *reclaim_start - start;
  size_t trailing_size = end - *reclaim_end;

  if (leading_size && leading_size < min_block_size) *reclaim_start += PAGE_SIZE;
  if (trailing_size && trailing_size < min_block_size) *reclaim_end -= PAGE_SIZE;

  return *reclaim_start < *reclaim_end;
}

static void heap_shrink(uintptr_t new_end) {
  struct heap_gap **link = &gap_list;

  while (*link && (*link)->end < new_end) {
    link = &(*link)->next;
  }

  if (*link && (*link)->end == new_end) {
    struct heap_gap *gap = *link;

    new_end = gap->start;
    *link = gap->next;

    KASSERT(!gap->next);

    heap_gap_free(gap);
  }

  heap_end = new_end;
}

static void heap_remove_reclaim_range(struct heap_block **link, uintptr_t reclaim_start,
                                      uintptr_t reclaim_end) {
  struct heap_block *block = *link;

  size_t leading_size = reclaim_start - (uintptr_t)block;
  size_t trailing_size = heap_block_end(block) - reclaim_end;

  struct heap_block *next = block->next;

  if (trailing_size) {
    struct heap_block *trailing = (struct heap_block *)reclaim_end;

    trailing->size = trailing_size - metadata_size;
    trailing->next = next;

    next = trailing;
  }

  if (leading_size) {
    block->size = leading_size - metadata_size;
    block->next = next;

    next = block;
  }

  *link = next;
}

static void heap_release_pages(uintptr_t start, uintptr_t end) {
  for (uintptr_t vaddr = start; vaddr < end; vaddr += PAGE_SIZE) {
    uintptr_t paddr;

    if (!vm_translate_kernel(vaddr, &paddr)) panic("Failed to translate heap page");
    if (!vm_unmap_kernel(vaddr)) panic("Failed to unmap heap page");

    page_free((void *)paddr_to_direct_vaddr(paddr));
  }
}

static void heap_reclaim_pages(struct heap_block **link) {
  uintptr_t reclaim_start;
  uintptr_t reclaim_end;

  if (!heap_find_reclaim_range(*link, &reclaim_start, &reclaim_end)) return;

  if (reclaim_end == heap_end) heap_shrink(reclaim_start);
  else if (!heap_gap_insert(reclaim_start, reclaim_end)) return;

  heap_remove_reclaim_range(link, reclaim_start, reclaim_end);

  heap_release_pages(reclaim_start, reclaim_end);
}

void kfree(void *ptr) {
  if (!ptr) return;

  heap_reclaim_pages(heap_insert_block((struct heap_block *)ptr - 1));
}
