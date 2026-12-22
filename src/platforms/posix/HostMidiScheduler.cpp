#include "HostMidiScheduler.h"
#include "HostAudioThread.h"
#include "HostClock.h"
#include "yiphopLog.h"

#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifdef __sgi
namespace
{
// IRIX rounds timed waits up to its 10 ms clock tick for programs without
// real-time priority, but a sleep shorter than a tick to its fast clock
// (fasthz, 1 ms; nanosleep(2)). So the wait ends this long before a message
// is due, and short sleeps cover the rest.
const uint64_t kFineUs = 20000;
const uint64_t kNapUs = 5000;
} // namespace
#endif

HostMidiScheduler::HostMidiScheduler()
    : sink(0), started(false), quit(false)
{
    pthread_mutex_init(&lock, 0);
    pthread_cond_init(&changed, 0);
}

HostMidiScheduler::~HostMidiScheduler()
{
    stop();
    pthread_cond_destroy(&changed);
    pthread_mutex_destroy(&lock);
}

bool HostMidiScheduler::start(Sink* s)
{
    if (started)
        return true;
    sink = s;
    quit = false;
    if (pthread_create(&thread, 0, run, this) != 0)
    {
        yiphopLog("yiphop: MIDI: no thread for timed output; the clock will be less steady\n");
        return false;
    }
    started = true;
    return true;
}

void HostMidiScheduler::stop()
{
    if (!started)
        return;
    pthread_mutex_lock(&lock);
    quit = true;
    pthread_cond_signal(&changed);
    pthread_mutex_unlock(&lock);
    pthread_join(thread, 0);
    started = false;
}

void HostMidiScheduler::schedule(uint64_t dueUs, const uint8_t* bytes, size_t count)
{
    Message m;
    if (count == 0 || count > sizeof(m.bytes))
        return;
    m.dueUs = dueUs;
    memset(m.bytes, 0, sizeof(m.bytes));
    memcpy(m.bytes, bytes, count);
    m.count = (uint8_t)count;
    pthread_mutex_lock(&lock);
    bool wasEmpty = queue.empty();
    if (!wasEmpty && m.dueUs < queue.back().dueUs)
        m.dueUs = queue.back().dueUs;
    queue.push_back(m);
    // Only a new first message changes how long the thread waits.
    if (wasEmpty)
        pthread_cond_signal(&changed);
    pthread_mutex_unlock(&lock);
}

void HostMidiScheduler::cancelClock()
{
    pthread_mutex_lock(&lock);
    std::deque<Message> kept;
    for (size_t i = 0; i < queue.size(); i++)
    {
        if (queue[i].bytes[0] != 0xF8)
            kept.push_back(queue[i]);
    }
    queue.swap(kept);
    pthread_mutex_unlock(&lock);
}

void* HostMidiScheduler::run(void* self)
{
    HostAudioThread::wakeOnTime();
    ((HostMidiScheduler*)self)->loop();
    return 0;
}

void HostMidiScheduler::loop()
{
    pthread_mutex_lock(&lock);
    for (;;)
    {
        if (queue.empty())
        {
            if (quit)
                break;
            pthread_cond_wait(&changed, &lock);
            continue;
        }
        uint64_t now = hostClockUs();
        uint64_t due = queue.front().dueUs;
        if (!quit && due > now)
        {
            uint64_t waitUs = due - now;
#ifdef __sgi
            if (waitUs <= kFineUs)
            {
                // Nothing queued meanwhile can come before this message.
                pthread_mutex_unlock(&lock);
                usleep((useconds_t)(waitUs < kNapUs ? waitUs : kNapUs));
                pthread_mutex_lock(&lock);
                continue;
            }
            waitUs -= kFineUs;
#endif
            // The condition's timeout is a time of day.
            struct timeval tv;
            gettimeofday(&tv, 0);
            uint64_t us = (uint64_t)tv.tv_usec + waitUs;
            struct timespec until;
            until.tv_sec = tv.tv_sec + (time_t)(us / 1000000);
            until.tv_nsec = (long)(us % 1000000) * 1000;
            pthread_cond_timedwait(&changed, &lock, &until);
            continue;
        }
        Message m = queue.front();
        queue.pop_front();
        pthread_mutex_unlock(&lock);
        sink->deliver(m.bytes, m.count);
        pthread_mutex_lock(&lock);
    }
    pthread_mutex_unlock(&lock);
}
