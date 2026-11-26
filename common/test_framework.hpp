#pragma once

#include <iostream>

namespace caro::test {

struct TestSuite {
    int passed{0};
    int failed{0};
};

} // namespace caro::test

#define CHECK(...)                                                                              \
    do {                                                                                        \
        if ((__VA_ARGS__)) {                                                                    \
            ++suite.passed;                                                                     \
        } else {                                                                                \
            ++suite.failed;                                                                     \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " #__VA_ARGS__ "\n";  \
        }                                                                                       \
    } while (false)
