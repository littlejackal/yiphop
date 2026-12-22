// Serial MIDI on IRIX through SGI's MIDI library, libmd (--midi libmd;
// HostMidi.h). A serial port reaches libmd once linked to the MIDI driver
// with startmidi(1), for example "startmidi -n Tezro -d /dev/ttyd3";
// internal interfaces (libmd's Software Synth) need no hardware.
// --midi-port NAME opens the interface whose name contains NAME (case
// ignored); without it, libmd's default interface.
//
// libmd is not thread-safe (its release notes), so every libmd call,
// mdInit and opening the ports included, runs on the MIDI thread
// (HostMidiThread.h). mdSend blocks while the interface queue is full and
// mdReceive while nothing has arrived, so both are called only once
// select() says the port is ready. Both ports use MD_NOSTAMP: events go out
// at once. Received SysEx is dropped, as the Tracker's MIDI library does.
#include "HostMidiBackends.h"
#include "HostUmp.h"
#include "yiphopLog.h"

#include <dmedia/midi.h>

#include <bstring.h> // select(2) on IRIX
#include <string.h>
#include <strings.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include <string>
#include <vector>

namespace
{
// select() on one descriptor, without waiting: readable (or writable) now.
bool ready(int fd, bool forWrite)
{
    if (fd < 0)
        return false;
    fd_set set;
    FD_ZERO(&set);
    FD_SET(fd, &set);
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    return select(fd + 1, forWrite ? 0 : &set, forWrite ? &set : 0, 0, &tv) > 0;
}

class LibmdBackend : public HostMidiThreadedBackend
{
  public:
    explicit LibmdBackend(const char* port) : want(port != 0 ? port : ""), in(0), out(0),
                                              inFd(-1), outFd(-1)
    {
    }
    virtual ~LibmdBackend() { close(); }
    // As they were when it was opened: libmd belongs to the MIDI thread.
    virtual void ports(std::vector<std::string>& names)
    {
        names.insert(names.end(), found.begin(), found.end());
    }

  protected:
    virtual bool threadOpen();
    virtual void threadClose();
    virtual void inputFds(std::vector<int>& fds);
    virtual void writeOutput(const uint8_t* bytes, size_t count);
    virtual void readInput(std::vector<uint8_t>& received);
    virtual uint64_t tick(uint64_t nowUs);

  private:
    void flush();

    std::string want;
    std::vector<std::string> found; // set before start() returns
    MDport in;
    MDport out;
    int inFd;
    int outFd;
    std::vector<MDevent> pending; // waiting for room in the interface queue
};

bool LibmdBackend::threadOpen()
{
    int count = mdInit();
    if (count <= 0)
    {
        yiphopLog("yiphop: libmd: no MIDI interfaces (link a serial port with startmidi)");
        return false;
    }
    const char* name = 0; // libmd's default interface
    bool exact = false;   // the whole name beats a part of one
    std::string names;
    for (int i = 0; i < count; i++)
    {
        const char* n = mdGetName(i);
        if (n == 0)
            continue;
        names += names.empty() ? "" : ", ";
        names += n;
        found.push_back(n);
        if (!want.empty() && !exact && want == n)
        {
            name = n;
            exact = true;
        }
        else if (name == 0 && hostMidiNameContains(n, want.c_str()))
            name = n;
    }
    if (!want.empty() && name == 0)
    {
        yiphopLog("yiphop: libmd: no MIDI interface called \"%s\" (have: %s)", want.c_str(),
                  names.c_str());
        return false;
    }
    in = mdOpenInPort((char*)name);
    out = mdOpenOutPort((char*)name);
    if (in == 0 || out == 0)
    {
        yiphopLog("yiphop: libmd: cannot open MIDI interface %s", name != 0 ? name : "(default)");
        threadClose();
        return false;
    }
    // Set once, straight after opening (mdSetStampMode(3dm)).
    mdSetStampMode(in, MD_NOSTAMP);
    mdSetStampMode(out, MD_NOSTAMP);
    inFd = mdGetFd(in);
    outFd = mdGetFd(out);
    yiphopLog("yiphop: libmd: MIDI in and out on %s (interfaces: %s)",
              name != 0 ? name : "the default interface", names.c_str());
    return true;
}

void LibmdBackend::threadClose()
{
    // Closing drops what is still queued (mdClosePort(3dm)): give the queue
    // a moment to drain first.
    for (int i = 0; i < 20 && !pending.empty(); i++)
    {
        flush();
        if (!pending.empty())
            usleep(5000);
    }
    if (in != 0)
        mdClosePort(in);
    if (out != 0)
        mdClosePort(out);
    in = out = 0;
    inFd = outFd = -1;
    pending.clear();
}

void LibmdBackend::inputFds(std::vector<int>& fds)
{
    if (inFd >= 0)
        fds.push_back(inFd);
}

// yiphop's bytes are whole messages (HostUartMidi sends no running status);
// libmd takes one MDevent per message.
void LibmdBackend::writeOutput(const uint8_t* bytes, size_t count)
{
    size_t i = 0;
    while (i < count)
    {
        int length = midi1MessageLength(bytes[i]);
        if (length == 0 || i + length > count)
        {
            i++; // SysEx, a stray data byte or a message cut short: dropped
            continue;
        }
        MDevent e;
        memset(&e, 0, sizeof(e));
        for (int k = 0; k < length; k++)
            e.msg[k] = (char)bytes[i + k];
        pending.push_back(e);
        i += length;
    }
    flush();
}

// Sends what the interface has room for now, one event at a time, so mdSend
// never blocks; tick() tries again soon for the rest.
void LibmdBackend::flush()
{
    size_t sent = 0;
    while (sent < pending.size() && ready(outFd, true))
    {
        if (mdSend(out, &pending[sent], 1) != 1)
        {
            yiphopLog("yiphop: libmd: sending failed; %u MIDI messages dropped",
                      (unsigned)(pending.size() - sent));
            sent = pending.size();
            break;
        }
        sent++;
    }
    pending.erase(pending.begin(), pending.begin() + sent);
}

void LibmdBackend::readInput(std::vector<uint8_t>& received)
{
    MDevent events[32];
    while (ready(inFd, false))
    {
        int n = mdReceive(in, events, 32);
        if (n <= 0)
            break;
        for (int i = 0; i < n; i++)
        {
            uint8_t status = (uint8_t)events[i].msg[0];
            if (status == 0xF0)
            {
                if (events[i].sysexmsg != 0)
                    mdFree(events[i].sysexmsg);
                continue;
            }
            int length = midi1MessageLength(status);
            for (int k = 0; k < length; k++)
                received.push_back((uint8_t)events[i].msg[k]);
        }
    }
}

uint64_t LibmdBackend::tick(uint64_t nowUs)
{
    (void)nowUs;
    if (!pending.empty())
    {
        flush();
        if (!pending.empty())
            return 1000; // the queue is full: try again in a millisecond
    }
    return 0;
}
} // namespace

HostMidiBackend* createLibmd(const char* port)
{
    LibmdBackend* backend = new LibmdBackend(port);
    if (!backend->start())
    {
        delete backend;
        return 0;
    }
    return backend;
}
