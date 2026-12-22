// Functions the core expects the platform to provide: logging, timing, a
// fixed-point sine and the audio "interrupt" guards.

#include "HostClock.h"
#include "yiphopLog.h"
#include <math.h>
#include <stdarg.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

void _debuglog(const char* msg)
{
    yiphopLog("%s\n", msg);
}

void _debuglogf(const char* format, ...)
{
    char line[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    yiphopLog("%s", line);
}

uint32_t cpuCycles()
{
    return (uint32_t)hostClockUs();
}

// Rounds to the nearest integer, halves to even: lrint() in the default
// rounding mode, which C++98 (and MIPSpro) does not have.
static double roundHalfEven(double x)
{
    double r = floor(x);
    double frac = x - r;
    if (frac > 0.5 || (frac == 0.5 && fmod(r, 2.0) != 0.0))
        r += 1.0;
    return r;
}

// Matches CMSIS arm_sin_q15: input 0..32767 covers one full turn, output Q15.
int16_t sin_q15(int16_t value)
{
    double phase = (double)(value & 0x7FFF) / 32768.0 * 2.0 * M_PI;
    double s = sin(phase) * 32768.0;
    if (s > 32767.0)
        s = 32767.0;
    if (s < -32768.0)
        s = -32768.0;
    return (int16_t)roundHalfEven(s);
}

// The interrupt guards (enableAudioInterrupt and friends) are in
// HostAudioThread.cpp, with the audio thread they guard against.

extern "C" void assert_func_play(const char* file, int line)
{
    yiphopLog("yiphop: assertion failed at %s:%d\n", file, line);
    abort();
}

// The Tracker mutes its output amplifier around power changes and SD access.
// There is no amplifier to switch here.
static bool s_audioOutMuted = false;

void muteAudioOutByKey()
{
    s_audioOutMuted = true;
}

void unmuteAudioOutByKey()
{
    s_audioOutMuted = false;
}

bool isAudioOutMuted()
{
    return s_audioOutMuted;
}
