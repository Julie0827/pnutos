#include "kernel/kprintf.h"
#include "test.h"

static void test_kprintf_basic() {
  kprintf(TEST_EXPECTED "A | hello | -123 | 123 | abc | 0x1234 | %%\n");
  kprintf(TEST_ACTUAL "%c | %s | %d | %u | %x | %p | %%\n", 'A', "hello", -123, 123U, 0xabcU,
          (void *)0x1234);
}

static void test_kprintf_long() {
  kprintf(TEST_EXPECTED "-12345678900 | 12345678900 | abcdef1234\n");
  kprintf(TEST_ACTUAL "%ld | %lu | %lx\n", -12345678900L, 12345678900UL, 0xabcdef1234UL);
}

static void test_kprintf_width() {
  kprintf(TEST_EXPECTED "<   A> | <hello   > | <   123> | <abc   >\n");
  kprintf(TEST_ACTUAL "<%4c> | <%-8s> | <%*d> | <%*x>\n", 'A', "hello", 6, 123, -6, 0xabcU);
}

static void test_kprintf_zero_padding() {
  kprintf(TEST_EXPECTED "<-0000123> | <00000abc> | <00000123> | <0x00001234>\n");
  kprintf(TEST_ACTUAL "<%08d> | <%08x> | <%0*u> | <%010p>\n", -123, 0xabcU, 8, 123U,
          (void *)0x1234);
}

static void test_kprintf_flags() {
  kprintf(TEST_EXPECTED "<-123  > | <abc   > | <0x1234  > | <   A> | <   hello>\n");
  kprintf(TEST_ACTUAL "<%-06d> | <%0-6x> | <%0*p> | <%04c> | <%08s>\n", -123, 0xabcU, -8,
          (void *)0x1234, 'A', "hello");
}

static void test_kprintf_incomplete() {
  kprintf(TEST_EXPECTED "%% | %%8 | %%- | %%08 | %%-08 | %%* | %%0* | %%-* | %%l\n");

  kprintf(TEST_ACTUAL "%");
  kprintf(" | %8");
  kprintf(" | %-");
  kprintf(" | %08");
  kprintf(" | %-08");
  kprintf(" | %*", 8);
  kprintf(" | %0*", 8);
  kprintf(" | %-*", 8);
  kprintf(" | %l");
  kprintf("\n");
}

static void test_kprintf_unsupported() {
  kprintf(TEST_EXPECTED "%%q | %%lq | %%8%% | %%08%% | A\n");
  kprintf(TEST_ACTUAL "%q | %lq | %8% | %08% | %c\n", 'A');
}

void test_kprintf() {
  test_kprintf_basic();
  test_blank_line();

  test_kprintf_long();
  test_blank_line();

  test_kprintf_width();
  test_blank_line();

  test_kprintf_zero_padding();
  test_blank_line();

  test_kprintf_flags();
  test_blank_line();

  test_kprintf_incomplete();
  test_blank_line();

  test_kprintf_unsupported();
  test_blank_line();
}
