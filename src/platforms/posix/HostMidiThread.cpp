#include "HostMidiThread.h"
#include "HostAudioThread.h"
#include "HostClock.h"
#include "yiphopLog.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#ifdef __sgi
#include <bstring.h> // select(2) on IRIX: FD_ZERO uses bzero
#else
#include <sys/select.h>
#endif
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

namespace
{
// The longest the thread sleeps with nothing to do: stop() wakes it through
// the pipe anyway, so this only bounds a lost wake.
const uint64_t kMaxWaitUs = 500000;
} // namespace

HostMidiThread::HostMidiThread()
    : client(0), started(false), quit(false), openDone(false), opened(false),
      syncWanted(0), syncDone(0), looping(false)
{
    wakePipe[0] = wakePipe[1] = -1;
    pthread_mutex_init(&lock, 0);
    pthread_cond_init(&openCond, 0);
    pthread_cond_init(&syncCond, 0);
}

HostMidiThread::~HostMidiThread()
{
    stop();
    pthread_cond_destroy(&syncCond);
    pthread_cond_destroy(&openCond);
    pthread_mutex_destroy(&lock);
}

bool HostMidiThread::start(Client* c)
{
    if (started)
        return false;
    if (pipe(wakePipe) != 0)
    {
        yiphopLog("yiphop: MIDI thread: no pipe (%s)\n", strerror(errno));
        return false;
    }
    // Neither end may block: a full pipe already means a wake is pending.
    fcntl(wakePipe[0], F_SETFL, fcntl(wakePipe[0], F_GETFL) | O_NONBLOCK);
    fcntl(wakePipe[1], F_SETFL, fcntl(wakePipe[1], F_GETFL) | O_NONBLOCK);
    client = c;
    quit = false;
    openDone = false;
    opened = false;
    if (pthread_create(&thread, 0, run, this) != 0)
    {
        yiphopLog("yiphop: MIDI thread: cannot start it\n");
        close(wakePipe[0]);
        close(wakePipe[1]);
        wakePipe[0] = wakePipe[1] = -1;
        return false;
    }
    pthread_mutex_lock(&lock);
    while (!openDone)
        pthread_cond_wait(&openCond, &lock);
    bool ok = opened;
    pthread_mutex_unlock(&lock);
    started = true;
    if (!ok)
    {
        stop();
        return false;
    }
    return true;
}

void HostMidiThread::stop()
{
    if (!started)
        return;
    quit = true;
    wake();
    pthread_join(thread, 0);
    close(wakePipe[0]);
    close(wakePipe[1]);
    wakePipe[0] = wakePipe[1] = -1;
    started = false;
    client = 0;
    outQueue.clear();
    inQueue.clear();
}

void HostMidiThread::wake()
{
    char byte = 0;
    // EAGAIN: the pipe is full, so the thread wakes anyway.
    if (write(wakePipe[1], &byte, 1) < 0 && errno != EAGAIN)
        yiphopLog("yiphop: MIDI thread: wake failed (%s)\n", strerror(errno));
}

void HostMidiThread::send(const uint8_t* bytes, size_t count)
{
    if (!started || count == 0)
        return;
    pthread_mutex_lock(&lock);
    bool wasEmpty = outQueue.empty();
    outQueue.insert(outQueue.end(), bytes, bytes + count);
    pthread_mutex_unlock(&lock);
    if (wasEmpty)
        wake();
}

void HostMidiThread::sync()
{
    if (!started)
        return;
    pthread_mutex_lock(&lock);
    unsigned wanted = ++syncWanted;
    pthread_mutex_unlock(&lock);
    wake();
    pthread_mutex_lock(&lock);
    while (looping && (int)(syncDone - wanted) < 0)
        pthread_cond_wait(&syncCond, &lock);
    pthread_mutex_unlock(&lock);
}

void HostMidiThread::receive(std::vector<HostMidiByte>& out)
{
    if (!started)
        return;
    pthread_mutex_lock(&lock);
    if (!inQueue.empty())
    {
        out.insert(out.end(), inQueue.begin(), inQueue.end());
        inQueue.clear();
    }
    pthread_mutex_unlock(&lock);
}

void* HostMidiThread::run(void* self)
{
    HostAudioThread::wakeOnTime();
    ((HostMidiThread*)self)->loop();
    return 0;
}

void HostMidiThread::loop()
{
    bool ok = client->threadOpen();
    pthread_mutex_lock(&lock);
    opened = ok;
    openDone = true;
    looping = ok;
    pthread_cond_signal(&openCond);
    pthread_mutex_unlock(&lock);
    if (!ok)
        return;

    std::vector<int> fds;
    std::vector<uint8_t> out, in;
    uint64_t waitUs = client->tick(hostClockUs());
    while (!quit)
    {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(wakePipe[0], &readSet);
        int maxFd = wakePipe[0];
        fds.clear();
        client->inputFds(fds);
        for (size_t i = 0; i < fds.size(); i++)
        {
            FD_SET(fds[i], &readSet);
            if (fds[i] > maxFd)
                maxFd = fds[i];
        }
        if (waitUs == 0 || waitUs > kMaxWaitUs)
            waitUs = kMaxWaitUs;
        struct timeval tv;
        tv.tv_sec = (long)(waitUs / 1000000);
        tv.tv_usec = (long)(waitUs % 1000000);
        int n = select(maxFd + 1, &readSet, 0, 0, &tv);
        if (n < 0 && errno != EINTR)
        {
            yiphopLog("yiphop: MIDI thread: select failed (%s)\n", strerror(errno));
            break;
        }
        uint64_t wokeUs = hostClockUs();
        if (n > 0 && FD_ISSET(wakePipe[0], &readSet))
        {
            char drain[64];
            while (read(wakePipe[0], drain, sizeof(drain)) > 0)
            {
            }
        }
        if (quit)
            break;

        pthread_mutex_lock(&lock);
        out.swap(outQueue);
        unsigned syncing = syncWanted;
        pthread_mutex_unlock(&lock);
        if (!out.empty())
        {
            client->writeOutput(&out[0], out.size());
            out.clear();
        }

        client->readInput(in);
        if (!in.empty())
        {
            pthread_mutex_lock(&lock);
            for (size_t i = 0; i < in.size(); i++)
            {
                HostMidiByte b;
                b.us = wokeUs;
                b.byte = in[i];
                inQueue.push_back(b);
            }
            pthread_mutex_unlock(&lock);
            in.clear();
        }
        waitUs = client->tick(hostClockUs());
        pthread_mutex_lock(&lock);
        if (syncDone != syncing)
        {
            syncDone = syncing;
            pthread_cond_signal(&syncCond);
        }
        pthread_mutex_unlock(&lock);
    }
    pthread_mutex_lock(&lock);
    looping = false;
    pthread_cond_signal(&syncCond);
    pthread_mutex_unlock(&lock);
    // What was sent just before stop(), note offs above all, still goes out.
    pthread_mutex_lock(&lock);
    out.swap(outQueue);
    pthread_mutex_unlock(&lock);
    if (!out.empty())
        client->writeOutput(&out[0], out.size());
    client->threadClose();
}
