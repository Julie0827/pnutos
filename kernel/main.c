#include "main.h"
#include "monitor.h"

[[noreturn]] void kernel_main() {
  monitor_run();

  while (1) {
  }
}
