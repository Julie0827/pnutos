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
  test_run("align", test_align);
#endif

#if TEST_ALL || TEST_BITMAP
  test_run("bitmap", test_bitmap);
#endif

  banner_section("Libc");

#if TEST_ALL || TEST_STRING
  test_run("string", test_string);
#endif

  banner_section("Kernel");

#if (TEST_ALL || TEST_KPRINTF_MANUAL) && !TEST_DISABLE_MANUAL
  test_manual("kprintf");
  test_kprintf();
#endif

#if TEST_ALL || TEST_PARSER
  test_run("parser", test_parser);
#endif

#if TEST_ALL || TEST_PAGE
  test_run("page", test_page);
#endif

#if TEST_ALL || TEST_HEAP
  test_run("heap", test_heap);
#endif

#if TEST_ALL || TEST_TIMER
  test_run("timer", test_timer);
#endif

#if TEST_ALL || TEST_PAGE_TABLE
  test_run("page table", test_page_table);
#endif

  banner_success("All tests passed!");

  finisher_exit();
}
