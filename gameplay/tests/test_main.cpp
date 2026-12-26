#include "TestFramework.h"
#include <cstring>
int main(int argc, char** argv)
{
    int run = 0, failedCases = 0;
    for (auto& c : eagetest::Registry())
    {
        if (argc > 1 && !std::strstr(c.name, argv[1])) continue;
        const int before = eagetest::Failures();
        c.fn();
        ++run;
        const bool ok = eagetest::Failures() == before;
        if (!ok) ++failedCases;
        std::printf("[%s] %s\n", ok ? " OK " : "FAIL", c.name);
    }
    std::printf("\nUruchomiono %d testow, niezaliczone: %d\n", run, failedCases);
    return failedCases == 0 ? 0 : 1;
}
