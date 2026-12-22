#ifndef PLATFORMS_POSIX_HOSTFLOAT_H_
#define PLATFORMS_POSIX_HOSTFLOAT_H_

// Denormal floats (a reverb or filter tail decaying towards zero) trap to
// the kernel on the R10000 family, which emulates each operation in
// software: on the SGI a decaying tail costs far more system time than the
// sound itself. Flushing them to zero costs nothing audible (the values are
// below 1e-38). The setting is per thread: call this at the start of every
// thread that runs the audio engine. Other hosts keep their defaults.
#if defined(__sgi)
#include <sys/fpu.h>
#endif

inline void hostFlushDenormals()
{
#if defined(__sgi)
    set_fpc_csr(get_fpc_csr() | FPCSR_FLUSH_ZERO);
#endif
}

#endif /* PLATFORMS_POSIX_HOSTFLOAT_H_ */
