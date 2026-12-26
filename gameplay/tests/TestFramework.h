#pragma once
// Minimalny framework testowy (bez zależności zewnętrznych).
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace eagetest
{
    struct Case { const char* name; std::function<void()> fn; };
    inline std::vector<Case>& Registry() { static std::vector<Case> r; return r; }
    inline int& Failures() { static int f = 0; return f; }
    struct Reg { Reg(const char* n, std::function<void()> f) { Registry().push_back({ n, std::move(f) }); } };
}
#define TEST(name) static void name(); static eagetest::Reg reg_##name(#name, name); static void name()
#define CHECK(cond) do { if (!(cond)) { std::printf("    FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++eagetest::Failures(); } } while (0)
#define CHECK_NEAR(a, b, tol) do { const double _a=(a), _b=(b); if (std::fabs(_a-_b) > (tol)) { std::printf("    FAIL %s:%d  %s=%g  %s=%g (tol %g)\n", __FILE__, __LINE__, #a, _a, #b, _b, (double)(tol)); ++eagetest::Failures(); } } while (0)
