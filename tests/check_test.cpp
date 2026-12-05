// check_test - release behaviour of Check.h (built with NDEBUG): a broken invariant evaluates to false, and each site logs once.
#ifndef NDEBUG
#define NDEBUG
#endif
#include "Check.h"
#include <cstdio>
#include <fstream>
#include <string>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)

int main()
{
    elog::SetLogPath("check_test.log");
    int ran = 0;
    for (int i = 0; i < 100; ++i)
    {
        if (!ESP_INVARIANT(i < 0, "first site")) ++ran;
        CHECK(ESP_INVARIANT(i >= 0, "never broken"));
        ESP_ERROR_ONCE("second site %d", i);
    }
    CHECK(ran == 100);
    elog::Close();
    std::ifstream in("check_test.log");
    std::string line;
    int first = 0, second = 0, never = 0;
    while (std::getline(in, line))
    {
        first += line.find("first site") != std::string::npos;
        second += line.find("second site 0") != std::string::npos;
        never += line.find("never broken") != std::string::npos;
    }
    CHECK(first == 1 && second == 1 && never == 0);
    std::printf(fails ? "%d failure(s)\n" : "ok\n", fails);
    return fails != 0;
}
