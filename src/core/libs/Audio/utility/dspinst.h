/* Audio Library for Teensy 3.X
 * Copyright (c) 2014, Paul Stoffregen, paul@pjrc.com
 *
 * Development of this audio library was funded by PJRC.COM, LLC by sales of
 * Teensy and Audio Adaptor boards.  Please support PJRC's efforts to develop
 * open source software by purchasing Teensy or other PJRC products.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice, development funding notice, and this permission
 * notice shall be included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */


/* yiphop: portable C versions of the Cortex-M4 DSP instructions the original
 * file wrapped in inline assembly. Results match the ARM instructions,
 * including saturation. Signed right shifts are assumed to be arithmetic,
 * which holds for GCC, Clang and MIPSpro.
 */

#ifndef dspinst_h_
#define dspinst_h_

#include <inttypes.h>
#include "cpp98.h"

// Two consecutive int16 samples as one word, the first in the bottom half
// (b) and the second in the top (t), as on the little-endian Teensy that
// the 16b/16t helpers below were written for. On a big-endian host a plain
// 32-bit load puts the first sample on top, so these swap the halves there.
static inline uint32_t load_2x16(const void* p)
{
    uint32_t v = *(const uint32_t*)p;
#if YIPHOP_LITTLE_ENDIAN
    return v;
#else
    return (v << 16) | (v >> 16);
#endif
}

static inline void store_2x16(void* p, uint32_t v)
{
#if YIPHOP_LITTLE_ENDIAN
    *(uint32_t*)p = v;
#else
    *(uint32_t*)p = (v << 16) | (v >> 16);
#endif
}

static inline int32_t dsp_sat(int64_t v, int bits)
{
    int64_t max = ((int64_t)1 << (bits - 1)) - 1;
    int64_t min = -((int64_t)1 << (bits - 1));
    if (v > max)
        return (int32_t)max;
    if (v < min)
        return (int32_t)min;
    return (int32_t)v;
}

static inline int32_t dsp_lo16(uint32_t v)
{
    return (int16_t)(v & 0xFFFF);
}

static inline int32_t dsp_hi16(uint32_t v)
{
    return (int16_t)(v >> 16);
}

// computes limit((val >> rshift), 2**bits)
static inline int32_t signed_saturate_rshift(int32_t val, int bits, int rshift)
{
    return dsp_sat(val >> rshift, bits);
}

// computes limit(val, 2**16)
static inline int16_t saturate16(int32_t val)
{
    return (int16_t)dsp_sat(val, 16);
}

// computes ((a[31:0] * b[15:0]) >> 16)
static inline int32_t signed_multiply_32x16b(int32_t a, uint32_t b)
{
    return (int32_t)(((int64_t)a * dsp_lo16(b)) >> 16);
}

// computes ((a[31:0] * b[31:16]) >> 16)
static inline int32_t signed_multiply_32x16t(int32_t a, uint32_t b)
{
    return (int32_t)(((int64_t)a * dsp_hi16(b)) >> 16);
}

// computes (((int64_t)a[31:0] * (int64_t)b[31:0]) >> 32)
static inline int32_t multiply_32x32_rshift32(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * b) >> 32);
}

// computes (((int64_t)a[31:0] * (int64_t)b[31:0] + 0x8000000) >> 32)
static inline int32_t multiply_32x32_rshift32_rounded(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * b + 0x80000000LL) >> 32);
}

// computes sum + (((int64_t)a[31:0] * (int64_t)b[31:0] + 0x8000000) >> 32)
static inline int32_t multiply_accumulate_32x32_rshift32_rounded(int32_t sum, int32_t a, int32_t b)
{
    return (int32_t)((((int64_t)sum << 32) + (int64_t)a * b + 0x80000000LL) >> 32);
}

// computes sum - (((int64_t)a[31:0] * (int64_t)b[31:0] + 0x8000000) >> 32)
static inline int32_t multiply_subtract_32x32_rshift32_rounded(int32_t sum, int32_t a, int32_t b)
{
    return (int32_t)((((int64_t)sum << 32) - (int64_t)a * b + 0x80000000LL) >> 32);
}

// computes (a[31:16] | (b[31:16] >> 16))
static inline uint32_t pack_16t_16t(int32_t a, int32_t b)
{
    return ((uint32_t)a & 0xFFFF0000u) | ((uint32_t)b >> 16);
}

// computes (a[31:16] | b[15:0])
static inline uint32_t pack_16t_16b(int32_t a, int32_t b)
{
    return ((uint32_t)a & 0xFFFF0000u) | ((uint32_t)b & 0x0000FFFFu);
}

// computes ((a[15:0] << 16) | b[15:0])
static inline uint32_t pack_16b_16b(int32_t a, int32_t b)
{
    return ((uint32_t)a << 16) | ((uint32_t)b & 0x0000FFFFu);
}

static inline uint32_t dsp_pack(int32_t hi, int32_t lo)
{
    return ((uint32_t)hi << 16) | ((uint32_t)lo & 0x0000FFFFu);
}

// computes (((a[31:16] + b[31:16]) << 16) | (a[15:0 + b[15:0]))  (saturates)
static inline uint32_t signed_add_16_and_16(uint32_t a, uint32_t b)
{
    return dsp_pack(dsp_sat(dsp_hi16(a) + dsp_hi16(b), 16), dsp_sat(dsp_lo16(a) + dsp_lo16(b), 16));
}

// computes (((a[31:16] - b[31:16]) << 16) | (a[15:0 - b[15:0]))  (saturates)
static inline int32_t signed_subtract_16_and_16(int32_t a, int32_t b)
{
    return (int32_t)dsp_pack(dsp_sat(dsp_hi16(a) - dsp_hi16(b), 16),
                             dsp_sat(dsp_lo16(a) - dsp_lo16(b), 16));
}

// computes out = (((a[31:16]+b[31:16])/2) <<16) | ((a[15:0]+b[15:0])/2)
static inline int32_t signed_halving_add_16_and_16(int32_t a, int32_t b)
{
    return (int32_t)dsp_pack((dsp_hi16(a) + dsp_hi16(b)) >> 1, (dsp_lo16(a) + dsp_lo16(b)) >> 1);
}

// computes out = (((a[31:16]-b[31:16])/2) <<16) | ((a[15:0]-b[15:0])/2)
static inline int32_t signed_halving_subtract_16_and_16(int32_t a, int32_t b)
{
    return (int32_t)dsp_pack((dsp_hi16(a) - dsp_hi16(b)) >> 1, (dsp_lo16(a) - dsp_lo16(b)) >> 1);
}

// computes (sum + ((a[31:0] * b[15:0]) >> 16))
static inline int32_t signed_multiply_accumulate_32x16b(int32_t sum, int32_t a, uint32_t b)
{
    return (int32_t)((uint32_t)sum + (uint32_t)signed_multiply_32x16b(a, b));
}

// computes (sum + ((a[31:0] * b[31:16]) >> 16))
static inline int32_t signed_multiply_accumulate_32x16t(int32_t sum, int32_t a, uint32_t b)
{
    return (int32_t)((uint32_t)sum + (uint32_t)signed_multiply_32x16t(a, b));
}

// computes logical and, forces compiler to allocate register and use single cycle instruction
static inline uint32_t logical_and(uint32_t a, uint32_t b)
{
    return a & b;
}

// computes ((a[15:0] * b[15:0]) + (a[31:16] * b[31:16]))
static inline int32_t multiply_16tx16t_add_16bx16b(uint32_t a, uint32_t b)
{
    return (int32_t)((uint32_t)(dsp_lo16(a) * dsp_lo16(b)) + (uint32_t)(dsp_hi16(a) * dsp_hi16(b)));
}

// computes ((a[15:0] * b[31:16]) + (a[31:16] * b[15:0]))
static inline int32_t multiply_16tx16b_add_16bx16t(uint32_t a, uint32_t b)
{
    return (int32_t)((uint32_t)(dsp_lo16(a) * dsp_hi16(b)) + (uint32_t)(dsp_hi16(a) * dsp_lo16(b)));
}

// computes sum += ((a[15:0] * b[15:0]) + (a[31:16] * b[31:16]))
static inline int64_t multiply_accumulate_16tx16t_add_16bx16b(int64_t sum, uint32_t a, uint32_t b)
{
    return sum + (int64_t)dsp_lo16(a) * dsp_lo16(b) + (int64_t)dsp_hi16(a) * dsp_hi16(b);
}

// computes sum += ((a[15:0] * b[31:16]) + (a[31:16] * b[15:0]))
static inline int64_t multiply_accumulate_16tx16b_add_16bx16t(int64_t sum, uint32_t a, uint32_t b)
{
    return sum + (int64_t)dsp_lo16(a) * dsp_hi16(b) + (int64_t)dsp_hi16(a) * dsp_lo16(b);
}

// computes ((a[15:0] * b[15:0])
static inline int32_t multiply_16bx16b(uint32_t a, uint32_t b)
{
    return dsp_lo16(a) * dsp_lo16(b);
}

// computes ((a[15:0] * b[31:16])
static inline int32_t multiply_16bx16t(uint32_t a, uint32_t b)
{
    return dsp_lo16(a) * dsp_hi16(b);
}

// computes ((a[31:16] * b[15:0])
static inline int32_t multiply_16tx16b(uint32_t a, uint32_t b)
{
    return dsp_hi16(a) * dsp_lo16(b);
}

// computes ((a[31:16] * b[31:16])
static inline int32_t multiply_16tx16t(uint32_t a, uint32_t b)
{
    return dsp_hi16(a) * dsp_hi16(b);
}

// computes (a - b), result saturated to 32 bit integer range
static inline int32_t substract_32_saturate(uint32_t a, uint32_t b)
{
    return dsp_sat((int64_t)(int32_t)a - (int64_t)(int32_t)b, 32);
}

// The ARM sticky saturation (Q) flag has no portable equivalent; nothing in
// yiphop reads it.
static inline uint32_t get_q_psr(void)
{
    return 0;
}

static inline void clr_q_psr(void) {}

// Multiply two S.31 fractional integers, and return the 32 most significant
// bits after a shift left by the constant z.
static inline int32_t multiply_32x32_rshift(int32_t x, int32_t y, int z)
{
    return (int32_t)(((int64_t)x * y) >> (31 - z));
}

#endif
