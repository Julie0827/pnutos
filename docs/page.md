# Physical Page Allocator

The physical page allocator manages allocatable physical pages in a region called the page pool.

## Configuration

- Page size: `4096` bytes (4 KiB)

## Memory Layout

The bitmap starts at the page-aligned top of the kernel stack and occupies a whole number of pages. The page pool occupies the remaining whole pages of RAM after the bitmap.

## Bitmap

The bitmap tracks whether each page in the page pool is free or allocated. Each page is represented by one bit in the bitmap.

- `0` - allocated
- `1` - free

### Bitmap Page Count

To determine the bitmap page count, let:

- `N` - total number of pages available for the bitmap and page pool
- `x` - bitmap page count

The page pool contains `N - x` pages. Since each bitmap page can store `PAGE_SIZE * 8` bits, the following must hold:

```text
x * PAGE_SIZE * 8 >= N - x
```

Rearranging:

```text
x * (PAGE_SIZE * 8 + 1) >= N
```

Therefore:

```text
x = ceil(N / (PAGE_SIZE * 8 + 1))
```

## Free List

Free pages are maintained as a singly linked list. Each free page stores a pointer to the next free page at the beginning of the page.

```text
        Free page       Free page               Free page
        +-----------+   +-----------+           +-----------+
head -->| next -----+-->| next -----+--> ... -->| next -----+--> NULL
        |           |   |           |           |           |
        |           |   |           |           |           |
        |           |   |           |           |           |
        +-----------+   +-----------+           +-----------+
```

## Allocation

Pages are allocated from the free list and zeroed before use.

## Freeing

Freed pages are returned to the free list. Invalid frees are detected, and the bitmap is used to detect double frees.

## Address Rebasing

The physical page allocator is initialized before virtual memory is enabled.

After the kernel enters the higher-half virtual address space, the allocator's internal addresses and free list pointers are rebased to their corresponding virtual addresses before the identity mappings are removed.

## Software Interface

```c
#define PAGE_SIZE 0x1000

void page_init();

void *page_alloc();
void page_free(void *ptr);

void page_rebase();

uintptr_t page_get_bitmap_start();
uintptr_t page_get_pool_start();
uintptr_t page_get_pool_end();

size_t page_free_count();
```

- `page_init()` - initializes the physical page allocator
- `page_alloc()` - allocates a page; returns its physical address before rebasing and its higher-half virtual address after rebasing
- `page_free()` - frees a page
- `page_rebase()` - rebases the allocator's internal addresses and free list pointers to higher-half virtual addresses
- `page_get_bitmap_start()` - returns the physical starting address of the bitmap
- `page_get_pool_start()` - returns the physical starting address of the page pool
- `page_get_pool_end()` - returns the exclusive physical end address of the page pool
- `page_free_count()` - returns the number of free pages
