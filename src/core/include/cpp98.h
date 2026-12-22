#ifndef CPP98_H_
#define CPP98_H_

// Stand-ins for C++11 features, for code that must build as C++98
// (MIPSpro 7.4 on IRIX).

#define YIPHOP_CAT_(a, b) a##b
#define YIPHOP_CAT(a, b) YIPHOP_CAT_(a, b)

// Compile-time check, like C++11 static_assert. The message is only for the
// reader: a failure shows up as a negative array size on this line.
#define YIPHOP_STATIC_ASSERT(cond, msg) \
    typedef char YIPHOP_CAT(yiphop_static_assert_line_, __LINE__)[(cond) ? 1 : -1]

// Alignment of a variable, like C++11 alignas. Put it after the declarator:
//   char buf[16] YIPHOP_ALIGNED(4);
// MIPSpro has no equivalent; there it is empty (only for buffers where
// alignment is a speed-up, never for storage that is cast to another type).
#if defined(__GNUC__)
#define YIPHOP_ALIGNED(n) __attribute__((aligned(n)))
#else
#define YIPHOP_ALIGNED(n)
#endif

// Byte order: YIPHOP_LITTLE_ENDIAN is 1 on little-endian targets (ARM, x86,
// Apple Silicon) and 0 on big-endian ones (MIPS on IRIX).
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__)
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define YIPHOP_LITTLE_ENDIAN 1
#else
#define YIPHOP_LITTLE_ENDIAN 0
#endif
#elif defined(__sgi) || defined(__MIPSEB__) || defined(_MIPSEB)
#define YIPHOP_LITTLE_ENDIAN 0
#else
#error "unknown byte order"
#endif

// Inlining hints (GCC/clang only; MIPSpro decides for itself).
#if defined(__GNUC__)
#define YIPHOP_ALWAYS_INLINE __attribute__((always_inline))
#define YIPHOP_NOINLINE      __attribute__((noinline))
#else
#define YIPHOP_ALWAYS_INLINE
#define YIPHOP_NOINLINE
#endif

// Compiler barrier: stops the compiler moving memory accesses across it.
#if defined(__GNUC__)
#define YIPHOP_COMPILER_BARRIER() __asm__ volatile("" ::: "memory")
#else
#define YIPHOP_COMPILER_BARRIER() ((void)0)
#endif

#include <inttypes.h>
#include <string.h>

// Number of leading zero bits; 32 for 0, as the Tracker's CLZ instruction
// (__builtin_clz(0) is undefined, and the loop below would never end).
inline int yiphopClz32(uint32_t x)
{
    if (x == 0)
        return 32;
#if defined(__GNUC__)
    return __builtin_clz(x);
#else
    int n = 0;
    while ((x & 0x80000000u) == 0)
    {
        x <<= 1;
        n++;
    }
    return n;
#endif
}

#endif
