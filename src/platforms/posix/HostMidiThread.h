#ifndef HOST_MIDI_THREAD_H_
#define HOST_MIDI_THREAD_H_

// A thread for MIDI backends that need one of their own (HostMidi.h): the
// network (sessions, pings, retransmission, a socket to wait on) and IRIX's
// libmd (not thread-safe: every send and receive must come from one thread,
// and a send can block). CoreMIDI needs none: it calls back on a thread of
// its own and sends from any thread.
//
// yiphop sends from the audio thread and the main loop (both with the audio
// lock held): send() only queues the bytes and wakes the thread through a
// pipe, so it never waits on the backend. The thread hands the queued bytes
// to the backend, waits with select() on the pipe, the backend's file
// descriptors and its next timer, and queues what the backend received for
// the main loop (receive()).
#include <inttypes.h>
#include <pthread.h>
#include <stddef.h>
#include <vector>
#include "HostMidi.h" // HostMidiByte

class HostMidiThread
{
  public:
    // The backend's side. Everything here is called on the MIDI thread only,
    // between start() and stop().
    class Client
    {
      public:
        virtual ~Client() {}
        // On the thread, before anything else (open ports, sockets); false
        // stops the thread.
        virtual bool threadOpen() { return true; }
        virtual void threadClose() {}
        // File descriptors to wait on for input (appended to fds).
        virtual void inputFds(std::vector<int>& fds) { (void)fds; }
        // Bytes to send: complete MIDI 1.0 messages, one or more.
        virtual void writeOutput(const uint8_t* bytes, size_t count) = 0;
        // After every wake (input, output, timer): append what has been
        // received. Must not block.
        virtual void readInput(std::vector<uint8_t>& in) = 0;
        // Timers: called after every wake with hostClockUs(); returns the
        // most microseconds to wait before the next call, or 0 for no timer.
        virtual uint64_t tick(uint64_t nowUs)
        {
            (void)nowUs;
            return 0;
        }
    };

    HostMidiThread();
    ~HostMidiThread();
    // Starts the thread for client; false if it cannot start or the client's
    // threadOpen() fails.
    bool start(Client* client);
    // Stops and joins the thread (the client's threadClose() runs on it).
    void stop();
    bool running() const { return started; }

    // Any thread: queue complete messages to send. Never blocks on the
    // backend.
    void send(const uint8_t* bytes, size_t count);
    // Waits until the thread has written everything queued so far and read
    // its input after that.
    void sync();
    // Any thread: append the bytes received since the last call, stamped
    // with when the thread woke for them.
    void receive(std::vector<HostMidiByte>& out);

  private:
    static void* run(void* self);
    void loop();
    void wake();

    Client* client;
    pthread_t thread;
    pthread_mutex_t lock;
    int wakePipe[2];
    bool started;
    volatile bool quit;
    // Set by the thread once threadOpen() has returned (opened: its result).
    bool openDone;
    bool opened;
    pthread_cond_t openCond;
    // sync(): the thread notes syncWanted as it takes the queue, and sets
    // syncDone to it once that pass is over (looping: false once it has ended).
    unsigned syncWanted; // lock
    unsigned syncDone;   // lock
    bool looping;        // lock
    pthread_cond_t syncCond;
    std::vector<uint8_t> outQueue; // lock
    std::vector<HostMidiByte> inQueue; // lock
};

#endif
