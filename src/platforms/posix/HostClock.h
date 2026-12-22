#ifndef HOSTCLOCK_H_
#define HOSTCLOCK_H_

#include <inttypes.h> // not <stdint.h>: MIPSpro allows that only in C99 mode

// Microseconds from an arbitrary start, for measuring intervals (timers,
// the audio thread, timing reports); not the time of day. Safe to call from
// any thread.
//
// On IRIX it reads the hardware cycle counter mapped into memory (0.14 us a
// read on a Tezro), not gettimeofday, which is a system call there (2.3 us)
// and was 11.5% of yiphop's CPU during playback. Elsewhere, gettimeofday.
uint64_t hostClockUs();

#endif /* HOSTCLOCK_H_ */
