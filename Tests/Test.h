#pragma once
#include <cmath>
#include <cstdlib>
#include <iostream>
inline int checks = 0;
inline void check(bool result, const char *expression, int line) {
    ++checks;
    if (!result) {
        std::cerr << "FAILED line " << line << ": " << expression << '\n';
        std::exit(1);
    }
}
#define CHECK(x) check(bool(x), #x, __LINE__)
#define NEAR(a, b, t) CHECK(std::abs((a) - (b)) <= (t))
