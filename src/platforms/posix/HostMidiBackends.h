#ifndef HOST_MIDI_BACKENDS_H_
#define HOST_MIDI_BACKENDS_H_

// MIDI backends (HostMidi.h) that run on a MIDI thread of their own
// (HostMidiThread.h). A subclass implements the thread's Client calls; send()
// and receive() go through the thread's queues. The subclass's destructor
// must call close() (the thread calls the subclass while it runs).
#include "HostMidi.h"
#include "HostMidiThread.h"

class HostMidiThreadedBackend : public HostMidiBackend, protected HostMidiThread::Client
{
  public:
    // Starts the thread (and the client's threadOpen() on it).
    bool start() { return thread.start(this); }
    virtual void send(const uint8_t* bytes, size_t count) { thread.send(bytes, count); }
    virtual void receive(std::vector<HostMidiByte>& out) { thread.receive(out); }
    virtual void sync() { thread.sync(); }
    virtual void close() { thread.stop(); }

  protected:
    HostMidiThread thread;
};

// For tests (--midi loopback): every message sent comes back in, through
// the thread, as a port wired from MIDI out to MIDI in would.
class HostMidiLoopback : public HostMidiThreadedBackend
{
  public:
    virtual ~HostMidiLoopback() { close(); }

  protected:
    virtual void writeOutput(const uint8_t* bytes, size_t count);
    virtual void readInput(std::vector<uint8_t>& in);

  private:
    std::vector<uint8_t> wire; // the MIDI thread only
};

#endif
