#include "yiphopLog.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

namespace
{
const long kMaxBytes = 4L * 1024 * 1024;
const int kRecentLines = 32;
const int kLineSize = 256;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
int fd = -1;
long written = 0;
bool full = false;
char dir[1024] = "";
struct timeval started;
bool startedSet = false;

// The last lines, for a crash report: a ring of fixed slots.
char recent[kRecentLines][kLineSize];
int recentNext = 0;
int recentCount = 0;

void writeAll(int to, const char* text, size_t n)
{
    while (n > 0)
    {
        ssize_t w = write(to, text, n);
        if (w < 0)
        {
            if (errno == EINTR)
                continue;
            return;
        }
        text += w;
        n -= (size_t)w;
    }
}

double secondsSinceStart()
{
    struct timeval now;
    gettimeofday(&now, 0);
    return (double)(now.tv_sec - started.tv_sec) + (now.tv_usec - started.tv_usec) / 1e6;
}
} // namespace

void yiphopLog(const char* format, ...)
{
    char line[1024];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (n < 0)
        return;
    if (n >= (int)sizeof(line))
        n = (int)sizeof(line) - 1;
    if (n == 0 || line[n - 1] != '\n')
    {
        if (n >= (int)sizeof(line) - 1)
            n = (int)sizeof(line) - 2;
        line[n++] = '\n';
        line[n] = 0;
    }

    pthread_mutex_lock(&lock);
    if (!startedSet)
    {
        gettimeofday(&started, 0);
        startedSet = true;
    }
    fflush(stderr);
    writeAll(2, line, (size_t)n);

    strncpy(recent[recentNext], line, kLineSize - 1);
    recent[recentNext][kLineSize - 1] = 0;
    recentNext = (recentNext + 1) % kRecentLines;
    if (recentCount < kRecentLines)
        recentCount++;

    if (fd >= 0 && !full)
    {
        char stamp[32];
        int s = snprintf(stamp, sizeof(stamp), "[%9.3f] ", secondsSinceStart());
        writeAll(fd, stamp, (size_t)s);
        writeAll(fd, line, (size_t)n);
        written += s + n;
        if (written > kMaxBytes)
        {
            const char* note = "[log full: nothing more is written this run]\n";
            writeAll(fd, note, strlen(note));
            full = true;
        }
    }
    pthread_mutex_unlock(&lock);
}

bool yiphopLogOpen(const char* dataDir)
{
    if (dataDir == 0 || dataDir[0] == 0)
        return false;
    char path[1200];
    char old[1200];
    snprintf(dir, sizeof(dir), "%s/Logs", dataDir);
    mkdir(dir, 0755);
    snprintf(path, sizeof(path), "%s/yiphop.log", dir);
    snprintf(old, sizeof(old), "%s/yiphop.log.1", dir);
    rename(path, old); // the run before; a missing file is fine

    pthread_mutex_lock(&lock);
    if (!startedSet)
    {
        gettimeofday(&started, 0);
        startedSet = true;
    }
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0644);
    written = 0;
    full = false;
    bool ok = fd >= 0;
    if (ok)
    {
        // The lines logged before the file was open (start-up), from the ring.
        int first = (recentNext - recentCount + kRecentLines) % kRecentLines;
        for (int i = 0; i < recentCount; i++)
        {
            const char* l = recent[(first + i) % kRecentLines];
            writeAll(fd, "[    0.000] ", 12);
            writeAll(fd, l, strlen(l));
        }
    }
    else
    {
        dir[0] = 0;
    }
    pthread_mutex_unlock(&lock);
    if (!ok)
        yiphopLog("yiphop: cannot write the log in %s/Logs\n", dataDir);
    return ok;
}

void yiphopLogClose()
{
    pthread_mutex_lock(&lock);
    if (fd >= 0)
        close(fd);
    fd = -1;
    pthread_mutex_unlock(&lock);
}

const char* yiphopLogDir()
{
    return dir;
}

int yiphopLogRecent(char* buf, int size)
{
    // No lock: called from a signal handler. A line being written at that
    // moment may come out torn; the rest are whole.
    int out = 0;
    int first = (recentNext - recentCount + kRecentLines) % kRecentLines;
    for (int i = 0; i < recentCount && out < size - 1; i++)
    {
        const char* l = recent[(first + i) % kRecentLines];
        for (int j = 0; l[j] != 0 && j < kLineSize && out < size - 1; j++)
            buf[out++] = l[j];
    }
    buf[out] = 0;
    return out;
}
