#ifndef HOST_MIDI_H_
#define HOST_MIDI_H_

// MIDI on the host (milestone M6). The Tracker speaks MIDI 1.0 through
// UartMidi (Platform.h): mtMidi.cpp sends from the sequencer (on the audio
// thread here) and from the main loop, both with the audio lock held, and
// polls isReadAvailable()/read() from the main loop. HostUartMidi turns
// those calls into MIDI 1.0 bytes for a backend, and the backend's bytes
// back into the Tracker's receive actions.
//
// Timing. Audio blocks are rendered in bursts, ahead of when they are heard.
// beginBlock() says when a block will be heard, smoothed over the bursts:
// - out: a message made while a block renders is sent when the block is
//   heard (clock ticks at their place inside it), by HostMidiScheduler. So
//   MIDI out is steady and in time with yiphop's own sound.
// - in: backends stamp bytes as they arrive, and a block takes those that
//   arrived up to the audio latency before it is heard. Every message then
//   waits equally long, so an external clock keeps its spacing (to a block,
//   2.9 ms, as on the Tracker).
// With virtual time nothing waits: messages go out and in at once.
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <deque>
#include <string>
#include <vector>
#include "HostMidiScheduler.h"
#include "Platform.h"

class HostTimer;

struct HostMidiByte
{
    uint64_t us; // when it arrived, as hostClockUs()
    uint8_t byte;
};

// Where MIDI goes and comes from: a port, a device, the network.
class HostMidiBackend
{
  public:
    virtual ~HostMidiBackend() {}
    // Complete MIDI 1.0 messages, at the time they should go out. Called
    // from HostMidiScheduler's thread, or from the main loop (virtual time);
    // never from two at once. Must not block.
    virtual void send(const uint8_t* bytes, size_t count) = 0;
    // Appends the bytes received since the last call. Audio lock held.
    virtual void receive(std::vector<HostMidiByte>& out) = 0;
    // Virtual time only, after send(): waits until the bytes have been
    // written and what came straight back can be received, so that a run does
    // not depend on how fast the backend's thread is.
    virtual void sync() {}
    // Before deleting: stop sending and receiving (stop the backend's
    // thread, close its ports). Main loop, after setBackend(0).
    virtual void close() {}
    // Appends the names of the ports there are to choose from, for the Config
    // menu. Main loop, while open.
    virtual void ports(std::vector<std::string>& names) { (void)names; }
};

// Whether name contains part, case ignored (never, for an empty part): how
// --midi-port finds ports.
bool hostMidiNameContains(const char* name, const char* part);

// MIDI 1.0 bytes to the Tracker's receive actions: running status,
// real-time bytes anywhere (even inside other messages), SysEx skipped.
// Channels are passed as 1-16, as the Tracker's MIDI library does; a note
// on with velocity 0 is passed as a note off.
class HostMidiParser
{
  public:
    HostMidiParser();
    void reset();
    // True when the byte completed a message (passed on to an action, or
    // ignored because the Tracker has no action for it).
    bool feed(uint8_t byte, const UartMidi::MidiReceiveActions& actions);

  private:
    uint8_t status; // of the message being read; 0: none, data bytes ignored
    uint8_t data[2];
    int have;
    int need;
    bool inSysEx;
    void dispatch(const UartMidi::MidiReceiveActions& actions);
};

class HostUartMidi : public UartMidi, private HostMidiScheduler::Sink
{
  public:
    HostUartMidi();
    // No backend: nothing goes out, and only scripted input comes in. While
    // running, between stopOutput() and startOutput(). Input not yet read is
    // dropped.
    void setBackend(HostMidiBackend* backend);
    void setTimer(HostTimer* timer);
    // Send messages at their times from now on (not with virtual time);
    // stopOutput() sends what is left and must come before closing the
    // backend.
    void startOutput();
    void stopOutput();
    // Around the rendering of an audio block, with the audio lock held.
    // heardUs: when the block will be heard, as far as the sound output can
    // tell now (HostTimer::nowUs()); latencyUs: how far ahead blocks are
    // rendered at most.
    void beginBlock(uint64_t heardUs, uint32_t latencyUs);
    void endBlock();
    // The output's queue changed length: do not smooth over the jump.
    void resetBlocks();
    // A clock tick offsetUs into the block (callback sends it).
    void clockTick(uint32_t offsetUs, void (*callback)());
    void cancelClock();
    // Writes every byte in and out to path ("-": standard output), one
    // message per line: "<ms> in|out 90 3C 64", with the time in
    // milliseconds to three places: when it arrived, or was sent.
    bool openLog(const char* path);
    // MIDI in from an input script (HostScript), as if it came from the
    // backend.
    void inject(const uint8_t* bytes, size_t count);

    virtual bool isReadAvailable();
    virtual void read();
    virtual void sendRealTime(MessageType messageType);
    virtual void sendControlChange(uint8_t index, uint8_t value, uint8_t channel);
    virtual void sendProgramChange(uint8_t programNumber, uint8_t channel);
    virtual void sendAfterTouch(uint8_t velocity, uint8_t channel);
    virtual void sendPolyPressure(uint8_t note, uint8_t value, uint8_t channel);
    virtual void sendPitchBend(int value, uint8_t channel);
    virtual void sendNoteOn(uint8_t note, uint8_t velocity, uint8_t channel);
    virtual void sendNoteOff(uint8_t note, uint8_t velocity, uint8_t channel);
    virtual void init();
    virtual void setReceiveActions(MidiReceiveActions* receiveActions);
    virtual void setReceiveNoteOnAction(void (*action)(uint8_t, uint8_t, uint8_t));

  private:
    HostMidiBackend* backend;
    HostTimer* timer;
    HostMidiScheduler scheduler;
    bool inBlock;
    bool blocksKnown;    // blockHeardUs follows the blocks before
    double blockHeardUs; // the block being rendered, smoothed
    uint32_t blockLatencyUs;
    uint32_t tickOffsetUs;
    FILE* log;
    MidiReceiveActions actions;
    HostMidiParser parser;
    std::vector<HostMidiByte> arrived; // from the backend, reused
    std::deque<HostMidiByte> in;       // received, not yet read
    std::vector<uint8_t> logIn; // the message being read, for the log
    void send(const uint8_t* bytes, size_t count);
    void sendChannel(uint8_t type, uint8_t channel, uint8_t a, uint8_t b, size_t count);
    virtual void deliver(const uint8_t* bytes, size_t count);
    void output(uint64_t us, const uint8_t* bytes, size_t count);
    bool due(const HostMidiByte& b) const;
    void logLine(uint64_t us, const char* way, const uint8_t* bytes, size_t count);
};

#endif
