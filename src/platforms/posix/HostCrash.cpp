#include "HostCrash.h"

#include "yiphopLog.h"

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

// Everything the handler writes is prepared here, before any crash: it may
// only use write(), open() and other async-signal-safe calls.
namespace
{
char aboutText[1024];
char coreText[1200];
char reportPath[1200];
char recentBuf[8192];

void put(int fd, const char* s)
{
    size_t n = strlen(s);
    while (n > 0)
    {
        ssize_t w = write(fd, s, n);
        if (w <= 0)
            return;
        s += w;
        n -= (size_t)w;
    }
}

// Unsigned number to text, without stdio.
void putNumber(int fd, unsigned long v, int base)
{
    char buf[32];
    int i = sizeof(buf) - 1;
    buf[i] = 0;
    do
    {
        int d = (int)(v % base);
        buf[--i] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        v /= base;
    } while (v != 0 && i > 0);
    if (base == 16)
        put(fd, "0x");
    put(fd, buf + i);
}

const char* signalName(int sig)
{
    switch (sig)
    {
        case SIGSEGV: return "SIGSEGV (bad memory access)";
        case SIGBUS: return "SIGBUS (bad memory access)";
        case SIGILL: return "SIGILL (illegal instruction)";
        case SIGFPE: return "SIGFPE (arithmetic error)";
        case SIGABRT: return "SIGABRT (abort, a failed check)";
        default: return "signal";
    }
}

void report(int fd, int sig, void* address)
{
    put(fd, "yiphop crashed: ");
    put(fd, signalName(sig));
    put(fd, ", signal ");
    putNumber(fd, (unsigned long)sig, 10);
    put(fd, ", address ");
    putNumber(fd, (unsigned long)address, 16);
    put(fd, "\n\n");
    put(fd, aboutText);
    put(fd, "\n");
    put(fd, coreText);
    put(fd, "\nThe last lines logged:\n");
    yiphopLogRecent(recentBuf, sizeof(recentBuf));
    put(fd, recentBuf);
}

void onCrash(int sig, siginfo_t* info, void*)
{
    void* address = info != 0 ? info->si_addr : 0;

    int fd = -1;
    if (reportPath[0] != 0)
    {
        // crash-SECONDS.txt: time() is async-signal-safe, strftime is not.
        char path[1300];
        strcpy(path, reportPath);
        size_t n = strlen(path);
        unsigned long t = (unsigned long)time(0);
        char digits[24];
        int i = sizeof(digits) - 1;
        digits[i] = 0;
        do
        {
            digits[--i] = (char)('0' + t % 10);
            t /= 10;
        } while (t != 0 && i > 0);
        if (n + strlen(digits + i) + 5 < sizeof(path))
        {
            strcat(path, digits + i);
            strcat(path, ".txt");
            fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        }
        if (fd >= 0)
        {
            report(fd, sig, address);
            close(fd);
            put(2, "\nyiphop crashed. Report: ");
            put(2, path);
            put(2, "\n");
        }
    }
    if (fd < 0)
        report(2, sig, address);

    // Let the signal finish the process, so the system writes a core.
    signal(sig, SIG_DFL);
    raise(sig);
}
} // namespace

void hostCrashInstall(const char* about)
{
    strncpy(aboutText, about, sizeof(aboutText) - 1);

    struct rlimit core;
    bool coreOn = false;
    if (getrlimit(RLIMIT_CORE, &core) == 0)
    {
        core.rlim_cur = core.rlim_max;
        setrlimit(RLIMIT_CORE, &core);
        coreOn = getrlimit(RLIMIT_CORE, &core) == 0 && core.rlim_cur != 0;
    }
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) == 0)
        strcpy(cwd, ".");
#if defined(__APPLE__)
    snprintf(coreText, sizeof(coreText),
             "Core file: %s (macOS writes cores to /cores/core.PID when they are enabled)\n",
             coreOn ? "allowed" : "off (core limit 0)");
#else
    snprintf(coreText, sizeof(coreText), "Core file: %s",
             coreOn ? "the system writes it as 'core' in the folder yiphop was started from: "
                    : "off: the core limit is 0 (in csh: limit coredumpsize unlimited)");
    if (coreOn)
        strncat(coreText, cwd, sizeof(coreText) - strlen(coreText) - 2);
    strncat(coreText, "\n", sizeof(coreText) - strlen(coreText) - 1);
#endif

    const char* dir = yiphopLogDir();
    if (dir[0] != 0)
        snprintf(reportPath, sizeof(reportPath), "%s/crash-", dir);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = onCrash;
    sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
    sigemptyset(&sa.sa_mask);
    int signals[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
    for (unsigned i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
        sigaction(signals[i], &sa, 0);

    yiphopLog("yiphop: %s", coreText);
}
