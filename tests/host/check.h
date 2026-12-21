// Minimal checks for the host tests: no third-party libraries.
#pragma once

#include <cstdio>

namespace test {
inline int &failures() {
  static int count = 0;
  return count;
}
}  // namespace test

#define CHECK(expr)                                                        \
  do {                                                                     \
    if (!(expr)) {                                                         \
      std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, \
                   #expr);                                                 \
      ++test::failures();                                                  \
    }                                                                      \
  } while (0)

namespace test {
inline int &passed_tests() {
  static int count = 0;
  return count;
}
inline int &failed_tests() {
  static int count = 0;
  return count;
}
// Summary in pytest format ("N passed" / "N failed").
inline int finish() {
  if (failed_tests() > 0)
    std::printf("%d failed, %d passed\n", failed_tests(), passed_tests());
  else
    std::printf("%d passed\n", passed_tests());
  return failed_tests() == 0 ? 0 : 1;
}
}  // namespace test

#define RUN(test_fn)                                                           \
  do {                                                                         \
    std::printf("[ RUN  ] %s\n", #test_fn);                                    \
    int before = test::failures();                                             \
    test_fn();                                                                 \
    bool ok = test::failures() == before;                                      \
    ++(ok ? test::passed_tests() : test::failed_tests());                      \
    std::printf("[ %s ] %s\n", ok ? " OK " : "FAIL", #test_fn);                \
  } while (0)

#define TEST_EXIT_CODE() (test::finish())
