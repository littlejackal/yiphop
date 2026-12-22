#ifndef X11CONVERT_H_
#define X11CONVERT_H_

// Converts a row of the frame (0xAARRGGBB) into a 32-bit image row for a
// visual with 8-bit channels at the given left shifts (red at rs, and so
// on); swap: the image's byte order differs from the host's. The common
// layouts get their own loops: profiling on a Tezro put the general loop at
// about a fifth of yiphop's CPU.
//
//   XRGB (rs 16, gs 8, bs 0): the frame itself without alpha (XQuartz,
//        most PC X servers)
//   XBGR (rs 0, gs 8, bs 16): red and blue swap places (SGI Impact, VPro)

#include <inttypes.h> // not <stdint.h>: MIPSpro allows that only in C99 mode

inline uint32_t x11SwapBytes(uint32_t v)
{
    return (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24);
}

// The XRGB and XBGR conversions of one pixel, and of two pixels in a 64-bit
// word: each 32-bit half is converted on its own (nothing shifts across the
// halves after masking), so the order of the pixels in the word, which
// depends on the host's byte order, does not matter.
inline uint32_t x11Xrgb(uint32_t p)
{
    return p & 0xFFFFFF;
}

inline uint32_t x11Xbgr(uint32_t p)
{
    return ((p >> 16) & 0xFF) | (p & 0xFF00) | ((p & 0xFF) << 16);
}

inline uint64_t x11Xrgb2(uint64_t p)
{
    return p & 0x00FFFFFF00FFFFFFULL;
}

inline uint64_t x11Xbgr2(uint64_t p)
{
    const uint64_t low = 0x000000FF000000FFULL, mid = 0x0000FF000000FF00ULL;
    return ((p >> 16) & low) | (p & mid) | ((p & low) << 16);
}

// Converts [x, n) with ONE on single pixels and TWO on pairs, where both
// rows allow 8-byte accesses (n32 and 64-bit hosts load a pair at once;
// about 20% faster than single pixels on a Tezro).
#define X11_CONVERT_LOOP(ONE, TWO)                                                       \
    {                                                                                    \
        if ((((unsigned long)(src + x) ^ (unsigned long)(dst + x)) & 7) == 0)            \
        {                                                                                \
            if (x < n && ((unsigned long)(src + x) & 7) != 0)                            \
            {                                                                            \
                dst[x] = ONE(src[x]);                                                    \
                x++;                                                                     \
            }                                                                            \
            const uint64_t* s2 = (const uint64_t*)(src + x);                             \
            uint64_t* d2 = (uint64_t*)(dst + x);                                         \
            int pairs = (n - x) / 2;                                                     \
            int i = 0;                                                                   \
            for (; i + 2 <= pairs; i += 2)                                               \
            {                                                                            \
                uint64_t a = s2[i], b = s2[i + 1];                                       \
                d2[i] = TWO(a);                                                          \
                d2[i + 1] = TWO(b);                                                      \
            }                                                                            \
            for (; i < pairs; i++)                                                       \
                d2[i] = TWO(s2[i]);                                                      \
            x += pairs * 2;                                                              \
        }                                                                                \
        for (; x < n; x++)                                                               \
            dst[x] = ONE(src[x]);                                                        \
    }

inline void x11ConvertRow32(const uint32_t* src, uint32_t* dst, int n, int rs, int gs, int bs,
                            bool swap)
{
    int x = 0;
    if (!swap && rs == 16 && gs == 8 && bs == 0)
    {
        X11_CONVERT_LOOP(x11Xrgb, x11Xrgb2)
        return;
    }
    if (!swap && rs == 0 && gs == 8 && bs == 16)
    {
        X11_CONVERT_LOOP(x11Xbgr, x11Xbgr2)
        return;
    }
    // Any other byte-channel layout.
    if (swap)
    {
        for (; x < n; x++)
        {
            uint32_t p = src[x];
            dst[x] = x11SwapBytes((((p >> 16) & 255) << rs) | (((p >> 8) & 255) << gs) | ((p & 255) << bs));
        }
    }
    else
    {
        for (; x < n; x++)
        {
            uint32_t p = src[x];
            dst[x] = (((p >> 16) & 255) << rs) | (((p >> 8) & 255) << gs) | ((p & 255) << bs);
        }
    }
}

#undef X11_CONVERT_LOOP

#endif /* X11CONVERT_H_ */
