#pragma once
// Tiny dependency free test runner.

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace m9test {

struct TestCase {
  const char* name;
  std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
  static std::vector<TestCase> r;
  return r;
}

inline int& failures() {
  static int f = 0;
  return f;
}

struct Registrar {
  Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

inline void fail(const char* file, int line, const std::string& what) {
  ++failures();
  std::printf("    FAIL %s:%d  %s\n", file, line, what.c_str());
}

}  // namespace m9test

#define M9_CAT2(a, b) a##b
#define M9_CAT(a, b) M9_CAT2(a, b)

#define TEST(name)                                                              \
  static void name();                                                           \
  static m9test::Registrar M9_CAT(reg_, name)(#name, name);                     \
  static void name()

#define CHECK(cond)                                         \
  do {                                                      \
    if (!(cond)) m9test::fail(__FILE__, __LINE__, #cond);   \
  } while (0)

#define CHECK_EQ(a, b)                                                       \
  do {                                                                       \
    if (!((a) == (b))) m9test::fail(__FILE__, __LINE__, #a " == " #b);       \
  } while (0)
