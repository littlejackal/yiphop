// Checks the integer square root behind the level meters and the recorder's
// gate (utility/sqrt_integer.h) and yiphopClz32 (cpp98.h), 0 included: the
// mean square of a nearly silent block rounds down to 0, which once hung
// yiphop on IRIX (issue #15). Run by make check.
// Prints each case that fails and exits 1 if any did.
#include "utility/sqrt_integer.h"

#include <stdio.h>
#include <unistd.h>

int main()
{
    int failures = 0;
    alarm(20); // a hang is a failure

    if (yiphopClz32(0) != 32)
    {
        printf("FAIL clz(0): %d, not 32\n", yiphopClz32(0));
        failures++;
    }
    for (int bit = 0; bit < 32; bit++)
    {
        uint32_t x = (uint32_t)1 << bit;
        if (yiphopClz32(x) != 31 - bit || yiphopClz32(x | (x - 1)) != 31 - bit)
        {
            printf("FAIL clz of bit %d\n", bit);
            failures++;
        }
    }

    if (sqrt_uint32(0) != 0 || sqrt_uint32_approx(0) != 0)
    {
        printf("FAIL sqrt(0): %u and %u, not 0\n", (unsigned)sqrt_uint32(0),
               (unsigned)sqrt_uint32_approx(0));
        failures++;
    }
    // Squares of the levels a 16-bit block can have: within 1 of the root.
    for (uint32_t r = 1; r <= 32768; r++)
    {
        uint32_t got = sqrt_uint32(r * r);
        if (got + 1 < r || got > r + 1)
        {
            printf("FAIL sqrt(%u): %u, not %u\n", (unsigned)(r * r), (unsigned)got, (unsigned)r);
            if (++failures > 20)
                break;
        }
    }

    if (failures == 0)
        printf("all level cases pass\n");
    return failures == 0 ? 0 : 1;
}
