#ifndef HOST_MIDI_SCHEDULER_H_
#define HOST_MIDI_SCHEDULER_H_

// Sends MIDI messages at their times. The Tracker's audio is rendered in
// bursts, whenever the sound output has room, so messages sent as they are
// made come out in bursts too. HostUartMidi gives each one the time its
// audio block is heard instead, and this thread sends it then.
//
// Order is kept: a message is never sent before one queued earlier, even
// with an earlier time (a note off from the main loop must not overtake its
// note on).
#include <inttypes.h>
#include <pthread.h>
#include <stddef.h>
#include <deque>

class HostMidiScheduler
{
  public:
    class Sink
    {
      public:
        virtual ~Sink() {}
        // On the scheduler's thread, at the message's time (or as soon as
        // possible after it).
        virtual void deliver(const uint8_t* bytes, size_t count) = 0;
    };

    HostMidiScheduler();
    ~HostMidiScheduler();
    bool start(Sink* sink);
    // Sends what is still queued at once (note offs must go out), then
    // stops the thread.
    void stop();
    bool running() const { return started; }

    // Any thread. One message of 1 to 3 bytes; dueUs as hostClockUs().
    void schedule(uint64_t dueUs, const uint8_t* bytes, size_t count);
    // Drops the clock ticks (F8) not yet sent.
    void cancelClock();

  private:
    struct Message
    {
        uint64_t dueUs;
        uint8_t bytes[3];
        uint8_t count;
    };

    static void* run(void* self);
    void loop();

    Sink* sink;
    pthread_t thread;
    pthread_mutex_t lock;
    pthread_cond_t changed;
    bool started;
    bool quit;                 // lock
    std::deque<Message> queue; // lock; times never go down
};

#endif
