#include "config.h"
#include "kernel/banner.h"
#include "kernel/finisher.h"
#include "kernel/memory_info.h"
#include "test.h"

[[noreturn]] void kernel_main() {
  banner_title("PnutOS Test Suite");

  memory_print_info();

  banner_section("Common");

#if TEST_ALL || TEST_ALIGN
  test_align();
  test_pass("align");
#endif

#if TEST_ALL || TEST_BITMAP
  test_bitmap();
  test_pass("bitmap");
#endif

  banner_section("Libc");

#if TEST_ALL || TEST_STRING
  test_string();
  test_pass("string");
#endif

  banner_section("Kernel");

#if (TEST_ALL || TEST_KPRINTF_MANUAL) && !TEST_DISABLE_MANUAL
  test_manual("kprintf");
  test_kprintf();
#endif

#if TEST_ALL || TEST_PARSER
  test_parser();
  test_pass("parser");
#endif

#if TEST_ALL || TEST_PAGE
  test_page();
  test_pass("page");
#endif

#if TEST_ALL || TEST_HEAP
  test_heap();
  test_pass("heap");
#endif

#if TEST_ALL || TEST_TIMER
  test_timer();
  test_pass("timer");
#endif

#if TEST_ALL || TEST_PAGE_TABLE
  test_page_table();
  test_pass("page table");
#endif

  banner_success("All tests passed!");

  finisher_exit();
}
