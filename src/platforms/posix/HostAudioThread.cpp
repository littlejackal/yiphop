#include "yiphopLog.h"
#include "HostAudioThread.h"
#include "HostFloat.h"
#include "HostClock.h"

#include "interruptsControl.h"

#ifdef __APPLE__
#include <mach/mach.h>
#include <mach/mach_time.h>
#include <mach/thread_policy.h>
#endif
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

namespace
{
// Set by start() before the thread exists, cleared by stop() after it ends.
bool threaded = false;
pthread_t mainThread;
pthread_t audioThread;
pthread_mutex_t audioLock;
bool lockReady = false;
bool stopping = false; // read and written with the lock held
HostAudioThread::PassFn threadPass = 0;
void* threadContext = 0;

// The main thread's side of the lock; only the main thread uses these.
bool held = false;          // the main thread holds the lock
int allowDepth = 0;         // nesting of allowAudioBegin()
bool guardTookLock = false; // a guard inside an allowed section took the lock
bool debug = false;         // YIPHOP_AUDIO_DEBUG
int guardWarnings = 0;
uint64_t heldSinceUs = 0;
uint32_t longestHoldUs = 0;

uint64_t nowUs()
{
    return hostClockUs();
}

bool onMainThread()
{
    return threaded && pthread_equal(pthread_self(), mainThread);
}

void take()
{
    pthread_mutex_lock(&audioLock);
    held = true;
    heldSinceUs = nowUs();
}

void release()
{
    uint64_t heldUs = nowUs() - heldSinceUs;
    if (heldUs > longestHoldUs)
        longestHoldUs = (uint32_t)heldUs;
    held = false;
    pthread_mutex_unlock(&audioLock);
}

// With priority inheritance where the system has it: while the main thread
// holds the lock the audio thread waits for, the main thread runs at the
// audio thread's priority.
void initLock()
{
    if (lockReady)
        return;
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    const char* protocol = "default";
#if defined(PTHREAD_PRIO_INHERIT) || (defined(_POSIX_THREAD_PRIO_INHERIT) && _POSIX_THREAD_PRIO_INHERIT > 0)
    if (pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT) == 0)
        protocol = "priority inheritance";
#endif
    if (pthread_mutex_init(&audioLock, &attr) != 0)
    {
        pthread_mutexattr_destroy(&attr);
        pthread_mutexattr_init(&attr);
        pthread_mutex_init(&audioLock, &attr);
        protocol = "default";
    }
    pthread_mutexattr_destroy(&attr);
    lockReady = true;
    if (debug)
        yiphopLog("yiphop: audio lock: %s\n", protocol);
}

void warnGuard(const char* what)
{
    if (debug && guardWarnings < 10)
    {
        guardWarnings++;
        yiphopLog("yiphop: audio guard %s inside an allowed section\n", what);
    }
}

void* run(void*)
{
    hostFlushDenormals();
    bool raised = HostAudioThread::raisePriority();
    if (debug)
        yiphopLog("yiphop: audio thread priority %s\n", raised ? "raised" : "unchanged");
    for (;;)
    {
        pthread_mutex_lock(&audioLock);
        bool stop = stopping;
        if (!stop)
            threadPass(threadContext);
        pthread_mutex_unlock(&audioLock);
        if (stop)
            break;
        usleep(1000);
    }
    return 0;
}
} // namespace

bool HostAudioThread::start(PassFn pass, void* context)
{
    if (threaded)
        return true;
    debug = getenv("YIPHOP_AUDIO_DEBUG") != 0;
    initLock();
    threadPass = pass;
    threadContext = context;
    stopping = false;
    mainThread = pthread_self();
    take();
    threaded = true;
    if (pthread_create(&audioThread, 0, run, 0) != 0)
    {
        threaded = false;
        release();
        return false;
    }
    return true;
}

void HostAudioThread::stop()
{
    if (!threaded)
        return;
    if (!held)
        take();
    stopping = true;
    release();
    pthread_join(audioThread, 0);
    threaded = false;
    allowDepth = 0;
    guardTookLock = false;
}

// IRIX real-time priorities need privileges; then it stays as it is.
bool HostAudioThread::raisePriority()
{
    struct sched_param param;
    int lo = sched_get_priority_min(SCHED_RR);
    int hi = sched_get_priority_max(SCHED_RR);
    if (lo < 0 || hi < lo)
        return false;
    param.sched_priority = lo + (hi - lo) / 2;
    return pthread_setschedparam(pthread_self(), SCHED_RR, &param) == 0;
}

bool HostAudioThread::wakeOnTime()
{
#ifdef __APPLE__
    mach_timebase_info_data_t base;
    mach_timebase_info(&base);
    double ticksPerMs = 1e6 * base.denom / base.numer;
    thread_time_constraint_policy_data_t policy;
    policy.period = 0; // not periodic
    policy.computation = (uint32_t)(0.5 * ticksPerMs);
    policy.constraint = (uint32_t)(1.0 * ticksPerMs);
    policy.preemptible = 1;
    if (thread_policy_set(pthread_mach_thread_np(pthread_self()), THREAD_TIME_CONSTRAINT_POLICY,
                          (thread_policy_t)&policy,
                          THREAD_TIME_CONSTRAINT_POLICY_COUNT) == KERN_SUCCESS)
        return true;
#endif
    return raisePriority();
}

bool HostAudioThread::running()
{
    return threaded;
}

uint32_t HostAudioThread::takeLongestHoldUs()
{
    uint32_t us = longestHoldUs;
    if (held)
    {
        uint64_t now = nowUs() - heldSinceUs;
        if (now > us)
            us = (uint32_t)now;
    }
    longestHoldUs = 0;
    return us;
}

// The Tracker's guards. The main thread already holds the lock outside
// allowed sections, so they matter only inside one (where none is expected:
// YIPHOP_AUDIO_DEBUG reports it); the audio thread itself (the "interrupt")
// never needs them. Not counted, like the hardware's.
void disableAudioInterrupt()
{
    if (onMainThread() && !held)
    {
        warnGuard("disable");
        take();
        guardTookLock = true;
    }
}

void enableAudioInterrupt()
{
    if (onMainThread() && guardTookLock)
    {
        guardTookLock = false;
        release();
    }
}

void disableGlobalInterrupts()
{
    disableAudioInterrupt();
}

void enableGlobalInterrupts()
{
    enableAudioInterrupt();
}

void allowAudioBegin()
{
    if (!onMainThread())
        return;
    if (allowDepth++ == 0 && held)
        release();
}

void allowAudioEnd()
{
    if (!onMainThread() || allowDepth == 0)
        return;
    if (--allowDepth == 0)
    {
        if (held)
        {
            // A guard left open keeps the lock, as it should.
            if (guardTookLock)
                warnGuard("left open");
            guardTookLock = false;
        }
        else
            take();
    }
}
