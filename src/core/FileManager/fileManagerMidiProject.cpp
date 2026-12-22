// yiphop: writes a project that plays MIDI instruments only, for testing
// MIDI out (docs/MIDI.md, "The MIDI test project"; tests/midi.sh plays it).
// Run by --make-midi-project NAME. No samples, so it is silent by itself.
//
// Four patterns of 32 steps at 120 BPM, 4 s each, played in turn by the song:
//   1  a C major scale from C3 up, three notes and a note off on each of
//      channels 1-8 in turn, so a missing or wrong note is easy to spot
//   2  each kind of message and MIDI effect, a track (and channel) for each
//   3  load: every step of all 8 tracks, on all 16 channels, with chords
//      and controllers; under what a MIDI cable carries (3125 bytes/s)
//   4  slow notes on channel 1, C2 to C5 and back, for a sampler or synth

#include "fileManager.h"
#include "fileManagerDefs.h"
#include "mtSequencer.h"
#include "mtStructs.h"
#include "yiphopLog.h"

#include <stdio.h>
#include <string.h>

extern Sequencer sequencer;

namespace
{
typedef Sequencer::strFxConsts Fx;
typedef Sequencer::strPattern::strTrack::strStep Step;

const int kMidiPatterns = 4;
const int kMidiSteps = 32;
const float kMidiTempo = 120.0f;

const int kScale[7] = { 0, 2, 4, 5, 7, 9, 11 };

int scaleNote(int first, int degree)
{
    return first + 12 * (degree / 7) + kScale[degree % 7];
}

// The MIDI instrument of a channel, 1-16.
uint8_t midiInstrument(int channel)
{
    return (uint8_t)(MIDI_INSTRUMENTS_START_IDX + channel - 1);
}

Step& put(Sequencer::strPattern& patt, int track, int step, int note, int channel)
{
    Step& s = patt.track[track].step[step];
    s.note = (int8_t)note;
    s.instrument = midiInstrument(channel);
    return s;
}

void putFx(Step& s, int slot, int type, int value)
{
    s.fx[slot].type = (uint8_t)type;
    s.fx[slot].value = (uint8_t)value;
}

void makeScale(Sequencer::strPattern& patt)
{
    for (int t = 0; t < 8; t++)
    {
        for (int i = 0; i < 3; i++)
            put(patt, t, t * 4 + i, scaleNote(48, t * 3 + i), t + 1);
        put(patt, t, t * 4 + 3, Sequencer::STEP_NOTE_OFF_DEFAULT, t + 1);
    }
}

void makeMessages(Sequencer::strPattern& patt)
{
    const int off = Sequencer::STEP_NOTE_OFF_DEFAULT;
    static const int controllers[6] = { Fx::FX_TYPE_SEND_CC_A, Fx::FX_TYPE_SEND_CC_B,
                                        Fx::FX_TYPE_SEND_CC_C, Fx::FX_TYPE_SEND_CC_D,
                                        Fx::FX_TYPE_SEND_CC_E, Fx::FX_TYPE_SEND_CC_F };

    // Channel 1: velocities, from volume 10 to 100 (velocity 12 to 127).
    for (int i = 0; i < 10; i++)
        putFx(put(patt, 0, i, 60, 1), 0, Fx::FX_TYPE_VOLUME, (i + 1) * 10);
    put(patt, 0, 10, off, 1);

    // Channel 2: chords (major, minor, 7th).
    putFx(put(patt, 1, 0, 60, 2), 0, Fx::FX_TYPE_MIDI_CHORD, 5);
    putFx(put(patt, 1, 4, 57, 2), 0, Fx::FX_TYPE_MIDI_CHORD, 4);
    putFx(put(patt, 1, 8, 55, 2), 0, Fx::FX_TYPE_MIDI_CHORD, 23);
    put(patt, 1, 12, off, 2);

    // Channel 3: the six controller effects A-F, as a new project sets them
    // (CC 1, 5, 7, 11 and 64, and program change), under a held note.
    for (int i = 0; i < 6; i++)
    {
        putFx(put(patt, 2, i * 2, i == 0 ? 60 : (int)Sequencer::STEP_NOTE_EMPTY, 3), 0,
              controllers[i], 10 + i * 20);
    }
    // Two at once, and the sustain pedal up again.
    putFx(put(patt, 2, 12, Sequencer::STEP_NOTE_EMPTY, 3), 0, controllers[0], 0);
    putFx(patt.track[2].step[12], 1, controllers[4], 0);
    put(patt, 2, 14, off, 3);

    // Channel 4: channel aftertouch (A) on a held note, then poly aftertouch
    // (B) on steps with notes: the firmware takes its note from the step, and
    // without one sends it for note 127.
    put(patt, 3, 0, 64, 4);
    for (int i = 1; i <= 4; i++)
    {
        putFx(put(patt, 3, i, Sequencer::STEP_NOTE_EMPTY, 4), 0, controllers[0], i * 30);
        putFx(put(patt, 3, i + 4, 64 + i, 4), 0, controllers[1], i * 30);
    }
    put(patt, 3, 10, off, 4);

    // Channel 5: the other two note offs (cut and fade).
    put(patt, 4, 0, 60, 5);
    put(patt, 4, 2, Sequencer::STEP_NOTE_OFF_CUT, 5);
    put(patt, 4, 4, 62, 5);
    put(patt, 4, 6, Sequencer::STEP_NOTE_OFF_FADE, 5);

    // Channel 6: gate length (a quarter, a half), and a step moved late.
    putFx(put(patt, 5, 0, 60, 6), 0, Fx::FX_TYPE_GATE_LENGTH, 25);
    putFx(put(patt, 5, 4, 62, 6), 0, Fx::FX_TYPE_GATE_LENGTH, 50);
    putFx(put(patt, 5, 8, 64, 6), 0, Fx::FX_TYPE_MICROMOVE, 50);
    put(patt, 5, 10, off, 6);

    // Channel 7: roll, four notes a step.
    putFx(put(patt, 6, 0, 60, 7), 0, Fx::FX_TYPE_ROLL, Fx::ROLL_PERIOD_1_4);
    put(patt, 6, 2, off, 7);

    // Channel 8: an arpeggio of a major chord, a note every two steps.
    putFx(put(patt, 7, 0, 60, 8), 0, Fx::FX_TYPE_MIDI_CHORD, 5);
    putFx(patt.track[7].step[0], 1, Fx::FX_TYPE_ARP, Fx::arpPeriod_1);
    put(patt, 7, 8, off, 8);
}

void makeLoad(Sequencer::strPattern& patt)
{
    for (int t = 0; t < 8; t++)
    {
        for (int s = 0; s < kMidiSteps - 1; s++)
        {
            Step& step = put(patt, t, s, 36 + (t * 7 + s * 5) % 48, 1 + t + 8 * (s % 2));
            putFx(step, 0, Fx::FX_TYPE_MIDI_CHORD, 5);
            putFx(step, 1, Fx::FX_TYPE_SEND_CC_A, (s * 4 + t) % 128);
        }
        put(patt, t, kMidiSteps - 1, Sequencer::STEP_NOTE_OFF_DEFAULT, 1);
    }
}

void makeSlow(Sequencer::strPattern& patt)
{
    static const int notes[8] = { 36, 43, 48, 55, 60, 72, 60, 48 };
    for (int i = 0; i < 8; i++)
    {
        put(patt, 0, i * 4, notes[i], 1);
        put(patt, 0, i * 4 + 3, Sequencer::STEP_NOTE_OFF_DEFAULT, 1);
    }
}
} // namespace

bool cFileManager::writeMidiProject(const char* name)
{
    static char path[PATCH_SIZE];
    if (!makeProjectFolders(name))
        return false;

    static Sequencer::strPattern pattern;
    for (int p = 0; p < kMidiPatterns; p++)
    {
        sequencer.clearPattern(&pattern);
        for (int t = 0; t < kAllTracks; t++)
            pattern.track[t].length = kMidiSteps - 1;
        switch (p)
        {
            case 0: makeScale(pattern); break;
            case 1: makeMessages(pattern); break;
            case 2: makeLoad(pattern); break;
            default: makeSlow(pattern); break;
        }
        snprintf(path, sizeof(path), cProjectsPatternFileFormat, "/Projects", name, p + 1);
        if (!writePatternFile(path, &pattern))
        {
            yiphopLog("MIDI project: cannot write %s\n", path);
            return false;
        }
    }

    static strMtProject project;
    getDefaultProject(&project);
    memset(project.song.playlist, 0, sizeof(project.song.playlist));
    for (int i = 0; i < kMidiPatterns; i++)
        project.song.playlist[i] = (uint8_t)(1 + i);
    project.song.playlistPos = 0;
    strMtValues& v = project.values;
    v.globalTempo = kMidiTempo;
    v.patternLength = kMidiSteps;
    v.actualPattern = 1;
    v.lastUsedInstrument = MIDI_INSTRUMENTS_START_IDX;
    memset(v.allPatternsBitmask, 0, sizeof(v.allPatternsBitmask));
    for (int p = 0; p < kMidiPatterns; p++)
        v.allPatternsBitmask[p] = p == 3 ? 0x01 : 0xFF; // the tracks with notes
    v.midiInstrument[3].ccOut[0] = MIDI_CC_SPECIAL_CHAN_AT;
    v.midiInstrument[3].ccOut[1] = MIDI_CC_SPECIAL_POLY_AT;
    v.projectNotSavedFlag = 0;
    if (!writeProjectFile(name, project))
        return false;

    yiphopLog("MIDI project: wrote /Projects/%s (%d patterns of %d steps, %.0f BPM)\n",
              name, kMidiPatterns, kMidiSteps, (double)kMidiTempo);
    return true;
}
