#ifndef MATHCOMPAT_H_
#define MATHCOMPAT_H_

#include <math.h>

// C99 math functions that IRIX's libm has but declares only for C (MIPSpro
// C++ sees none of them). Use them unqualified (roundf, not std::roundf).
#if defined(__sgi) && defined(__cplusplus)
extern "C" {
float roundf(float);
double round(double);
float log2f(float);
double log2(double);
long lrint(double);
}
#endif

#endif
