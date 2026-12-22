#include "HostClock.h"

#include <pthread.h>
#include <sys/time.h>

#ifdef __sgi
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/syssgi.h>
#include <unistd.h>
#endif

namespace
{
uint64_t timeOfDayUs()
{
    struct timeval tv;
    gettimeofday(&tv, 0);
    return (uint64_t)tv.tv_sec * 1000000u + (uint64_t)tv.tv_usec;
}

#ifdef __sgi
// The cycle counter: syssgi gives its physical address and tick length;
// /dev/mmem lets any user map that page read-only.
volatile uint64_t* counter64 = 0;
volatile uint32_t* counter32 = 0;
uint64_t picosPerTick = 0;
uint64_t startTicks = 0;
uint32_t lastTicks32 = 0;
uint64_t high32 = 0; // wraps of a 32-bit counter (single-threaded use only)

pthread_once_t once = PTHREAD_ONCE_INIT;

void mapCounter()
{
    unsigned int ps = 0;
    __psunsigned_t phys = (__psunsigned_t)syssgi(SGI_QUERY_CYCLECNTR, &ps);
    int size = (int)syssgi(SGI_CYCLECNTR_SIZE);
    if (phys == (__psunsigned_t)-1 || ps == 0)
        return;
    int fd = open("/dev/mmem", O_RDONLY);
    if (fd < 0)
        return;
    long page = getpagesize();
    __psunsigned_t offset = phys & (page - 1);
    void* base = mmap(0, (size_t)page, PROT_READ, MAP_PRIVATE, fd, (off_t)(phys - offset));
    close(fd);
    if (base == MAP_FAILED)
        return;
    char* at = (char*)base + offset;
    picosPerTick = ps;
    // The pointer last: hostClockUs() skips pthread_once once it is set.
    if (size == 64)
    {
        startTicks = *(volatile uint64_t*)at;
        counter64 = (volatile uint64_t*)at;
    }
    else
    {
        lastTicks32 = *(volatile uint32_t*)at;
        startTicks = lastTicks32;
        counter32 = (volatile uint32_t*)at;
    }
}
#endif
} // namespace

uint64_t hostClockUs()
{
#ifdef __sgi
    if (counter64 == 0 && counter32 == 0)
        pthread_once(&once, mapCounter);
    if (counter64 != 0)
        return (*counter64 - startTicks) * picosPerTick / 1000000u;
    if (counter32 != 0)
    {
        // Not on the machines we target (theirs are 64-bit), and not
        // thread-safe; kept so a 32-bit counter still counts up.
        uint32_t t = *counter32;
        if (t < lastTicks32)
            high32 += (uint64_t)1 << 32;
        lastTicks32 = t;
        return (high32 + t - startTicks) * picosPerTick / 1000000u;
    }
#endif
    return timeOfDayUs();
}
