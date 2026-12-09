#include <cstdio>

#include "test_framework.h"

int main() {
  int failedTests = 0;
  for (const auto& t : m9test::registry()) {
    const int before = m9test::failures();
    t.fn();
    const bool ok = m9test::failures() == before;
    if (!ok) ++failedTests;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", t.name);
  }
  std::printf("\n%zu tests, %d failed\n", m9test::registry().size(), failedTests);
  return failedTests == 0 ? 0 : 1;
}
