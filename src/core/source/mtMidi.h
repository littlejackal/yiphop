#ifndef SOURCE_MTMIDI_H_
#define SOURCE_MTMIDI_H_

#include <inttypes.h>

typedef uint8_t byte;

const uint32_t MIDI_REFRESH_TIME_US = 500;

static const int kMidiPitchbendMin = -8192;
static const int kMidiPitchbendMax = 8191;

static const int kMaxMidiVelocity = 127;

// yiphop has MIDI only on the serial port, which plays the Tracker's MIDI
// jacks; the Tracker's USB MIDI choices are gone. These values are stored in
// yiphop's settings file, not in projects.
enum enClockOut
{
    clockOut_Off,
    clockOut_jack,
    clockOut_count
};

enum enNotesIn
{
    notesIn_None,
    notesIn_jack,
    notesIn_count
};

enum enCCIn
{
    ccIn_None,
    ccIn_jack,
    ccIn_count
};

enum enProgramChangeIn
{
    programChangeIn_None,
    programChangeIn_jack,
    programChangeIn_count
};

enum enNotesOut
{
    notesOut_mode_None,
    notesOut_mode_jack,
    notesOut_mode_count
};

enum enClockIn
{
    clockIn_Internal,
    clockIn_Jack,
    clockIn_count
};

const uint8_t ALL_CC_CHANNELS = 0;
const uint8_t ALL_PROGRAM_CHANGE_CHANNELS = 0;
class UartMidi;

void midiInit(UartMidi* uartMidi);
void midiUpdate();
void handleJackNoteOn(byte channel, byte pitch, byte velocity);
void handleJackNoteOff(byte channel, byte pitch, byte velocity);


// hocki clocki
void midiSetAudioBlockStartUs(uint32_t blockStartUs);
void midiSetClockSubBlockOffsetUs(uint32_t offsetUs);
void sendMidiStart();
void sendMidiClock();
void sendMidiStop();

void receiveJackStart();
void receiveJackStop();
void receiveJackContinue();
void receiveJackClock();
void handleJackSongPosition(unsigned int);

void handleJackControlChange(byte channel, byte number, byte value);

void handleJackProgramChange(byte channel, byte program);

void receiveClock();
void receiveStart();
void receiveContinue();
void receiveStop();

void sendCC(uint8_t index, uint8_t value, uint8_t channel, bool toSynth);
void sendProgramChange(uint8_t value, uint8_t channel, bool toSynth);
void sendAfterTouch(uint8_t value, uint8_t channel, bool toSynth);
void sendPolyPressure(uint8_t note, uint8_t value, uint8_t channel, bool toSynth);
void sendPitchbend(int16_t value, int8_t channel, bool toSynth);
void sendMidiNoteOn(uint8_t note, uint8_t velo, uint8_t channel, bool toSynth);
void sendMidiNoteOff(uint8_t note, uint8_t velo, uint8_t channel, bool toSynth);

void resetMidi();
void setHandleNoteOnAction(void (*action)(uint8_t, uint8_t, uint8_t));
void sendNoteOnRaw(uint8_t note, uint8_t velo, uint8_t channel);

#endif /* SOURCE_MTMIDI_H_ */
