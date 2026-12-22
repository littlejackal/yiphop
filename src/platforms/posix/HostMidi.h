#ifndef HOST_MIDI_H_
#define HOST_MIDI_H_

// MIDI on the host (milestone M6). The Tracker speaks MIDI 1.0 through
// UartMidi (Platform.h): mtMidi.cpp sends from the sequencer (on the audio
// thread here) and from the main loop, both with the audio lock held, and
// polls isReadAvailable()/read() from the main loop. HostUartMidi turns
// those calls into MIDI 1.0 bytes for a backend, and the backend's bytes
// back into the Tracker's receive actions.
//
// Bytes in pass through a queue: a backend that receives on a thread of its
// own (the network, a clock that must stay steady) can fill it later
// without changing anything here.
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <vector>
#include "Platform.h"

// Where MIDI goes and comes from: a port, a device, the network.
class HostMidiBackend
{
  public:
    virtual ~HostMidiBackend() {}
    // Complete MIDI 1.0 messages. Called with the audio lock held, from the
    // audio thread or the main loop: must not block.
    virtual void send(const uint8_t* bytes, size_t count) = 0;
    // Appends the bytes received since the last call. Main loop.
    virtual void receive(std::vector<uint8_t>& out) = 0;
    // Before deleting: stop sending and receiving (stop the backend's
    // thread, close its ports). Main loop, after setBackend(0).
    virtual void close() {}
};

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

class HostUartMidi : public UartMidi
{
  public:
    HostUartMidi();
    // No backend: nothing goes out, and only scripted input comes in.
    void setBackend(HostMidiBackend* backend);
    void setTimer(Timer* timer);
    // Writes every byte in and out to path ("-": standard output), one
    // message per line: "<ms> in|out 90 3C 64".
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
    Timer* timer;
    FILE* log;
    MidiReceiveActions actions;
    HostMidiParser parser;
    std::vector<uint8_t> injected;
    std::vector<uint8_t> in; // received, not yet read
    size_t inNext;
    std::vector<uint8_t> logIn; // the message being read, for the log
    void send(const uint8_t* bytes, size_t count);
    void sendChannel(uint8_t type, uint8_t channel, uint8_t a, uint8_t b, size_t count);
    void logLine(const char* way, const uint8_t* bytes, size_t count);
};

#endif
