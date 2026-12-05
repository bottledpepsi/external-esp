// TokenRandom.cpp - the operating system's random generator for Token.cpp.
#include "Token.h"
#include <cstdio>
#ifdef _WIN32
#include "Platform.h"
#include <bcrypt.h>
#endif

namespace token::detail
{
    bool RandomBytes(unsigned char* out, size_t n)
    {
#ifdef _WIN32
        return BCryptGenRandom(nullptr, out, static_cast<ULONG>(n), BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#else
        std::FILE* f = std::fopen("/dev/urandom", "rb");
        if (!f) return false;
        const size_t got = std::fread(out, 1, n, f);
        std::fclose(f);
        return got == n;
#endif
    }
} // namespace token::detail
