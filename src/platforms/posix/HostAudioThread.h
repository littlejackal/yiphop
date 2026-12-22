#ifndef HOSTAUDIOTHREAD_H_
#define HOSTAUDIOTHREAD_H_

// The Tracker's audio on a thread of its own, and the audio lock it shares
// with the main loop.
//
// On the Tracker, audio blocks are rendered in an interrupt that can cut into
// the main loop anywhere except where the main loop masks it
// (AudioNoInterrupts() and friends). Here one lock stands for that: the audio
// thread holds it while it renders, and the main thread holds it all the time
// except in sections that touch nothing the audio uses (composing the screen,
// presenting it, sleeping), which it marks with allowAudioBegin() and
// allowAudioEnd() (interruptsControl.h). So the audio runs alongside the
// drawing, where the time goes, but never in the middle of the Tracker's own
// logic, and a slow frame no longer holds back the audio. The other way
// round, a slow step of the Tracker's own logic (tracker->update(), such as a
// step of loading a file) still does: YIPHOP_TIMING shows the longest hold.
//
// Without the thread (rendering, virtual time, no sound) the lock functions
// do nothing and the main loop renders the audio itself, as before.
#include <inttypes.h>

// Terms: the audio lock is the mutex; a guard is disableAudioInterrupt() /
// enableAudioInterrupt(); an allowed section runs between allowAudioBegin()
// and allowAudioEnd(); a pass is one call of the PassFn.
class HostAudioThread
{
  public:
    typedef void (*PassFn)(void* context);

    // On the main thread: from now on the main thread holds the audio lock,
    // and a new thread calls pass(context) about every millisecond with the
    // lock held (a pass: render what the output has room for). False if the
    // thread cannot be started (nothing changes).
    static bool start(PassFn pass, void* context);
    // On the main thread: stops and joins the thread; the lock functions
    // do nothing again.
    static void stop();
    static bool running();
    // The longest the main thread held the lock in one stretch since the
    // last call, in microseconds: how long the audio could not run.
    static uint32_t takeLongestHoldUs();
    // Raises the calling thread above the main one, if the system lets an
    // ordinary user ask for it.
    static bool raisePriority();
    // For a thread that does little but must wake on time (MIDI): on macOS
    // its real-time class, without which timers run up to 15 ms late;
    // elsewhere raisePriority().
    static bool wakeOnTime();
};

#endif
