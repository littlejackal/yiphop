// yiphop: writes the test project (docs/TESTING.md), whose sound and screens
// tests/references.sh and tests/screenshots.sh compare with checksums. Run by
// --make-test-project NAME. Unlike the stress project, which plays everything
// at once, it plays things one at a time, a track each, so that the stem and
// the place in the song that changed say what broke:
//   1  the eight play modes, a track each
//   2  instrument settings: filters, envelopes, LFOs, overdrive, bit depth,
//      sends, tuning, volume and panning
//   3, 4  every step effect that changes how a sample sounds on its own,
//      three values each (kFx below)
//   5  two effects at once, the pairs that act on each other
//   6  note offs, tracks of different lengths, a long (streamed) sample and
//      a stereo one
//   7  the effects that act on the whole song: tempo, swing, pattern break
//   8  every roll and arpeggio speed and direction, and every slice
// Changing anything here changes the checksums: add new cases as new patterns.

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

const int kTestPatterns = 8;
const int kTestSteps = 32;
const float kTestTempo = 180.0f; // a pattern lasts 2.7 s
const uint32_t kFrames = 32768;
const uint32_t kLongFrames = 140000; // over kStreamThresholdBytes
const int kWindow = 2048;            // of the wavetable

// The instruments: the play modes first (instrument = enum value), then one
// for each group of settings.
enum
{
    kInstLowPass = playModeCount, // 8
    kInstHighPass,
    kInstBandPass,
    kInstEnvelope,
    kInstPanLfo,
    kInstTuneLfo,
    kInstCrushed,
    kInstSends,
    kInstLong, // 16
    kInstStereo,
    kInstFilterShape,
    kTestInstruments
};

void putLe16(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

void putLe32(uint8_t* p, uint32_t v)
{
    putLe16(p, v);
    putLe16(p + 2, v >> 16);
}

uint8_t wavFile[44 + kLongFrames * 2];

// One period of a wave, phase 0-65535, integers only (the same everywhere).
int wave(int shape, uint32_t phase)
{
    int p = (int)(phase & 0xFFFF);
    switch (shape)
    {
        case 0: return p - 32768;                                  // saw
        case 1: return p < 32768 ? 32767 : -32768;                 // square
        default: return p < 32768 ? p * 2 - 32768 : 98303 - p * 2; // triangle
    }
}

// Writes the instrument's WAV to wavFile and returns its size. Notes start
// loud and fade, so where a sample is played from can be heard.
uint32_t makeWav(int idx)
{
    uint32_t frames = idx == kInstLong ? kLongFrames : kFrames;
    int channels = idx == kInstStereo ? 2 : 1;
    uint32_t bytes = frames * channels * 2;
    uint8_t* h = wavFile;
    memcpy(h, "RIFF", 4);
    putLe32(h + 4, 36 + bytes);
    memcpy(h + 8, "WAVEfmt ", 8);
    putLe32(h + 16, 16);
    putLe16(h + 20, 1);
    putLe16(h + 22, channels);
    putLe32(h + 24, 44100);
    putLe32(h + 28, 44100 * channels * 2);
    putLe16(h + 32, channels * 2);
    putLe16(h + 34, 16);
    memcpy(h + 36, "data", 4);
    putLe32(h + 40, bytes);

    for (uint32_t i = 0; i < frames; i++)
    {
        int s;
        if (idx == playModeWavetable)
        {
            // From a triangle in the first window to a saw in the last.
            uint32_t phase = (i % kWindow) * (65536 / kWindow);
            int windows = (int)(frames / kWindow);
            int w = (int)(i / kWindow);
            s = (wave(2, phase) * (windows - 1 - w) + wave(0, phase) * w) / (windows - 1) / 2;
        }
        else
        {
            // About 130 Hz, rising a step each quarter of the sample.
            uint32_t quarter = i / (frames / 4);
            int fade = 256 - (int)(i / (frames / 192));
            s = wave(idx % 3, i * (194 + 48 * quarter)) / 2 * fade / 256;
        }
        putLe16(wavFile + 44 + i * channels * 2, (uint32_t)s);
        if (channels == 2)
            putLe16(wavFile + 46 + i * 4, (uint32_t)(wave(1, i * 291) / 8));
    }
    return 44 + bytes;
}

void setLfo(strInstrument& in, int env, int shape, int speed)
{
    in.envelope[env].enable = 1;
    in.envelope[env].loop = 1;
    in.lfo[env].shape = (uint8_t)shape;
    in.lfo[env].speed = (uint8_t)speed;
    in.lfo[env].amount = 0.75f;
}

void makeInstrument(int idx, strInstrument& in)
{
    static const char* const names[kTestInstruments] = {
        "one shot", "loop",      "loop back", "ping-pong", "slice",   "beat slice",
        "wavetable", "granular", "low pass",  "high pass", "band pass", "envelope",
        "pan lfo",  "tune lfo",  "crushed",   "sends",     "long",    "stereo",
        "filter shape"
    };
    in = defaultInstrumentParams;
    in.isActive = 1;
    snprintf(in.sample.file_name, sizeof(in.sample.file_name), "%s", names[idx]);
    in.sample.length = idx == kInstLong ? kLongFrames : kFrames;
    in.sample.address = (int16_t*)0;
    in.playMode = (uint8_t)(idx < playModeCount ? idx : (int)playModeLoopForward);
    in.loopPoint1 = MAX_16BIT / 4;
    in.loopPoint2 = MAX_16BIT / 2;

    switch (idx)
    {
        case playModeSingleShot:
            in.startPoint = MAX_16BIT / 16;
            in.endPoint = MAX_16BIT / 4 * 3;
            break;
        case playModeSlice:
        case playModeBeatSlice:
            in.sliceNumber = 8;
            for (int i = 0; i < 8; i++)
                in.slices[i] = (uint16_t)(i * (MAX_16BIT / 8));
            break;
        case playModeWavetable:
            in.sample.type = mtSampleTypeWavetable;
            in.sample.wavetable_window_size = kWindow;
            in.sample.wavetableWindowNumber = kFrames / kWindow;
            setLfo(in, envWtPos, lfoShapeTriangle, 8);
            break;
        case playModeGranular:
            in.granular.grainLength = 2000;
            in.granular.currentPosition = MAX_16BIT / 3;
            in.granular.shape = granularShapeGauss;
            in.granular.type = granularLoopPingPong;
            setLfo(in, envGranPos, lfoShapeSaw, 6);
            break;
        case kInstLowPass:
        case kInstHighPass:
        case kInstBandPass:
            in.filterEnable = 1;
            in.filterType = (uint8_t)(lowPass + idx - kInstLowPass);
            in.cutOff = 0.3f;
            in.resonance = 2.5f;
            in.envelope[envCutoff].enable = 1;
            in.envelope[envCutoff].attack = 400;
            in.envelope[envCutoff].amount = 0.5f;
            break;
        case kInstEnvelope:
            in.envelope[envAmp].delay = 50;
            in.envelope[envAmp].attack = 150;
            in.envelope[envAmp].hold = 50;
            in.envelope[envAmp].decay = 200;
            in.envelope[envAmp].sustain = 0.4f;
            in.envelope[envAmp].release = 300;
            in.glide = 300;
            break;
        case kInstPanLfo:
            setLfo(in, envPan, lfoShapeSquare, 10);
            in.volume = 35;
            break;
        case kInstTuneLfo:
            setLfo(in, envFinetune, lfoShapeRandom, 12);
            in.tune = 5;
            in.fineTune = -30;
            break;
        case kInstCrushed:
            in.overdrive = 60;
            in.bitDepth = 6;
            in.panning = 20;
            break;
        case kInstSends:
            in.delaySend = 70;
            in.reverbSend = 70;
            in.panning = 80;
            break;
        case kInstFilterShape: // FILTER_ENV acts on a wavetable envelope
            in.filterEnable = 1;
            in.filterType = lowPass;
            in.cutOff = 0.2f;
            in.resonance = 2.0f;
            in.envelope[envCutoff].enable = 1;
            in.envelope[envCutoff].loop = 2;
            in.envelope[envCutoff].decay = 600;
            in.lfo[envCutoff].shape = lfoShapeTriangle;
            break;
        case kInstLong: in.playMode = playModeSingleShot; break;
        default: break;
    }
}

Step& put(Sequencer::strPattern& patt, int track, int step, int note, int instrument)
{
    Step& s = patt.track[track].step[step];
    s.note = (int8_t)note;
    s.instrument = (uint8_t)instrument;
    return s;
}

void putFx(Step& s, int slot, int type, int value)
{
    s.fx[slot].type = (uint8_t)type;
    s.fx[slot].value = (uint8_t)value;
}

// Effects stay on until turned off: ends a case, the note too.
void endCase(Sequencer::strPattern& patt, int track, int step)
{
    Step& s = put(patt, track, step, Sequencer::STEP_NOTE_OFF_CUT, 0);
    putFx(s, 0, Fx::FX_TYPE_OFF, 0);
    putFx(s, 1, Fx::FX_TYPE_OFF, 0);
}

// Three instruments a track, 10 steps apart.
void makeInstrumentPattern(Sequencer::strPattern& patt, int first)
{
    for (int t = 0; t < 8; t++)
    {
        put(patt, t, 0, 48, first + t);
        put(patt, t, 10, 60, first + t);
        put(patt, t, 20, 67, first + t);
        put(patt, t, 28, Sequencer::STEP_NOTE_OFF_DEFAULT, first + t);
    }
}

// Every effect on its own: the instrument that shows it and three values.
struct FxCase
{
    uint8_t type;
    uint8_t instrument;
    uint8_t values[3];
};

const FxCase kFx[] = {
    { Fx::FX_TYPE_MICROMOVE, playModeSingleShot, { 25, 50, 100 } },
    { Fx::FX_TYPE_ROLL, playModeSingleShot, { 2, 13, 25 } },
    { Fx::FX_TYPE_CHANCE, playModeSingleShot, { 50, 103, 140 } },
    { Fx::FX_TYPE_RANDOM_NOTE, playModeSingleShot, { 3, 12, 24 } },
    { Fx::FX_TYPE_RANDOM_INSTRUMENT, playModeSingleShot, { 1, 2, 3 } },
    { Fx::FX_TYPE_RANDOM_VOLUME, playModeSingleShot, { 20, 50, 100 } },
    { Fx::FX_TYPE_VOLUME, playModeLoopForward, { 10, 40, 100 } },
    { Fx::FX_TYPE_GLIDE, playModeLoopForward, { 20, 50, 90 } },

    { Fx::FX_TYPE_GATE_LENGTH, playModeLoopForward, { 10, 50, 90 } },
    { Fx::FX_TYPE_GRANULAR_LENGTH, playModeGranular, { 5, 40, 90 } },
    { Fx::FX_TYPE_POSITION, playModeSingleShot, { 20, 50, 80 } },
    { Fx::FX_TYPE_VOLUME_LFO, playModeLoopForward, { 8, 14, 20 } },
    { Fx::FX_TYPE_PANNING_LFO, kInstPanLfo, { 4, 14, 20 } },
    { Fx::FX_TYPE_SAMPLE_SLICE, playModeSlice, { 1, 4, 7 } },
    { Fx::FX_TYPE_REVERSE_PLAYBACK, playModeSingleShot, { 1, 0, 1 } },
    { Fx::FX_TYPE_FILTER_LOWPASS, playModeLoopForward, { 10, 40, 80 } },

    { Fx::FX_TYPE_FILTER_HIGHPASS, playModeLoopForward, { 10, 40, 80 } },
    { Fx::FX_TYPE_FILTER_BANDPASS, playModeLoopForward, { 10, 40, 80 } },
    { Fx::FX_TYPE_DELAY_SEND, playModeSingleShot, { 20, 50, 100 } },
    { Fx::FX_TYPE_PANNING, playModeLoopForward, { 0, 30, 100 } },
    { Fx::FX_TYPE_REVERB_SEND, playModeSingleShot, { 20, 50, 100 } },
    { Fx::FX_TYPE_FINETUNE_LFO, kInstTuneLfo, { 4, 14, 20 } },
    { Fx::FX_TYPE_MICROTUNING, playModeLoopForward, { 0, 60, 198 } },
    { Fx::FX_TYPE_FILTER_LFO, kInstLowPass, { 4, 14, 20 } },

    { Fx::FX_TYPE_POSITION_LFO, playModeWavetable, { 4, 14, 20 } },
    { Fx::FX_TYPE_OVERDRIVE, playModeLoopForward, { 20, 50, 100 } },
    { Fx::FX_TYPE_BIT_DEPTH, playModeLoopForward, { 4, 8, 12 } },
    { Fx::FX_TYPE_TUNE, playModeLoopForward, { 12, 30, 48 } },
    { Fx::FX_TYPE_SLIDE_UP, playModeLoopForward, { 10, 60, 255 } },
    { Fx::FX_TYPE_SLIDE_DOWN, playModeLoopForward, { 10, 60, 255 } },
    { Fx::FX_TYPE_AMP_ENV, kInstEnvelope, { 5, 60, 200 } },
    { Fx::FX_TYPE_FILTER_ENV, kInstFilterShape, { 5, 60, 200 } },
};
const int kFxCount = (int)(sizeof(kFx) / sizeof(kFx[0]));

// Two effects a track, 16 steps each, in slot 1 and then slot 2.
void makeFxPattern(Sequencer::strPattern& patt, int first)
{
    for (int i = 0; i < 16 && first + i < kFxCount; i++)
    {
        const FxCase& c = kFx[first + i];
        int track = i % 8;
        int half = i / 8;
        for (int v = 0; v < 3; v++)
            putFx(put(patt, track, half * 16 + v * 4, 48 + v * 7, c.instrument), half, c.type,
                  c.values[v]);
        endCase(patt, track, half * 16 + 14);
    }
}

void makePairs(Sequencer::strPattern& patt)
{
    static const uint8_t pairs[8][5] = {
        // type and value in slot 1, type and value in slot 2, instrument
        { Fx::FX_TYPE_MIDI_CHORD, 5, Fx::FX_TYPE_ARP, 5, playModeLoopForward },
        { Fx::FX_TYPE_VOLUME, 50, Fx::FX_TYPE_RANDOM_VALUE, 40, playModeLoopForward },
        { Fx::FX_TYPE_ROLL, 4, Fx::FX_TYPE_VOLUME, 60, playModeSingleShot },
        { Fx::FX_TYPE_CHANCE, 50, Fx::FX_TYPE_ROLL, 3, playModeSingleShot },
        { Fx::FX_TYPE_SAMPLE_SLICE, 3, Fx::FX_TYPE_REVERSE_PLAYBACK, 1, playModeSlice },
        { Fx::FX_TYPE_FILTER_LOWPASS, 60, Fx::FX_TYPE_FILTER_LFO, 12, playModeLoopForward },
        { Fx::FX_TYPE_GLIDE, 60, Fx::FX_TYPE_MICROTUNING, 150, playModePingpong },
        { Fx::FX_TYPE_POSITION, 40, Fx::FX_TYPE_GATE_LENGTH, 50, playModeGranular },
    };
    for (int t = 0; t < 8; t++)
    {
        for (int i = 0; i < 6; i++)
        {
            Step& s = put(patt, t, i * 5, 48 + (i * 5) % 12, pairs[t][4]);
            putFx(s, 0, pairs[t][0], pairs[t][1]);
            putFx(s, 1, pairs[t][2], pairs[t][3]);
        }
        endCase(patt, t, 30);
    }
}

void makeNotes(Sequencer::strPattern& patt)
{
    static const int offs[3] = { Sequencer::STEP_NOTE_OFF_DEFAULT, Sequencer::STEP_NOTE_OFF_CUT,
                                 Sequencer::STEP_NOTE_OFF_FADE };
    static const int lengths[3] = { 5, 7, 12 };
    for (int t = 0; t < 3; t++)
    {
        for (int i = 0; i < 2; i++)
        {
            put(patt, t, i * 16, 48 + i * 7, kInstEnvelope);
            put(patt, t, i * 16 + 8, offs[t], kInstEnvelope);
        }
        put(patt, 3 + t, 0, 60 + t * 4, playModeSingleShot);
        put(patt, 3 + t, lengths[t] / 2, 72 + t * 4, playModeSingleShot);
        patt.track[3 + t].length = (uint8_t)(lengths[t] - 1);
    }
    put(patt, 6, 0, 60, kInstLong);
    put(patt, 6, 31, Sequencer::STEP_NOTE_OFF_CUT, kInstLong);
    put(patt, 7, 0, 60, kInstStereo);
    put(patt, 7, 16, 53, kInstStereo);
    put(patt, 7, 31, Sequencer::STEP_NOTE_OFF_CUT, kInstStereo);
}

void makeGlobals(Sequencer::strPattern& patt)
{
    for (int s = 0; s < kTestSteps; s++)
        put(patt, 0, s, 60 + s % 5, playModeSingleShot);
    putFx(patt.track[0].step[4], 0, Fx::FX_TYPE_TEMPO, 120);
    putFx(patt.track[0].step[8], 0, Fx::FX_TYPE_TEMPO, 60);
    putFx(patt.track[0].step[14], 1, Fx::FX_TYPE_SWING, 70);
    putFx(patt.track[0].step[26], 0, Fx::FX_TYPE_BREAK_PATTERN, 1);
}
// Arpeggios of a major chord from step on, each held for a step more than
// its period, so that its second note is heard.
void makeArps(Sequencer::strPattern& patt, int track, int firstPeriod, int lastPeriod, int option)
{
    static const int steps[Fx::arpPeriodsCount] = { 9, 7, 5, 4, 3, 3, 3, 3, 3, 3, 3 };
    int step = 0;
    for (int period = firstPeriod; period <= lastPeriod; period++)
    {
        Step& s = put(patt, track, step, 60, playModeLoopForward);
        putFx(s, 0, Fx::FX_TYPE_MIDI_CHORD, 5);
        putFx(s, 1, Fx::FX_TYPE_ARP, 1 + period + option * Fx::arpPeriodsCount);
        step += steps[period];
    }
    endCase(patt, track, step);
}

void makeSpeeds(Sequencer::strPattern& patt)
{
    // Rolls: the speeds, then the directions (volume and note).
    const int speeds = Fx::ROLL_PERIOD_MAX + 1;
    for (int i = Fx::ROLL_PERIOD_1_1; i <= Fx::ROLL_PERIOD_MAX; i++)
        putFx(put(patt, 0, (i - 1) * 3, 60, playModeSingleShot), 0, Fx::FX_TYPE_ROLL, i);
    endCase(patt, 0, 30);
    for (int i = 0; i <= Fx::rollNoteDir_max; i++)
        putFx(put(patt, 1, i * 5, 60, playModeSingleShot), 0, Fx::FX_TYPE_ROLL,
              Fx::ROLL_PERIOD_1_2 + i * speeds);
    endCase(patt, 1, 30);

    makeArps(patt, 2, Fx::arpPeriod_8, Fx::arpPeriod_3, Fx::arpOption_up);
    makeArps(patt, 3, Fx::arpPeriod_2, Fx::arpPeriod_1_8, Fx::arpOption_up);
    makeArps(patt, 4, Fx::arpPeriod_2, Fx::arpPeriod_1_8, Fx::arpOption_down);
    makeArps(patt, 5, Fx::arpPeriod_2, Fx::arpPeriod_1_8, Fx::arpOption_random);

    for (int i = 0; i < 8; i++)
    {
        putFx(put(patt, 6, i * 3, 60, playModeSlice), 1, Fx::FX_TYPE_SAMPLE_SLICE, i);
        put(patt, 7, i * 3, 48 + i, playModeBeatSlice);
    }
    endCase(patt, 6, 30);
    endCase(patt, 7, 30);
}
} // namespace

bool cFileManager::writeTestProject(const char* name)
{
    static char path[PATCH_SIZE];
    if (!makeProjectFolders(name))
        return false;

    static strInstrumentFile instrumentFile;
    static strInstrument instrument;
    for (int i = 0; i < kTestInstruments; i++)
    {
        makeInstrument(i, instrument);
        memset(&instrumentFile, 0, sizeof(instrumentFile));
        writeInstrumentToFileStruct(&instrument, &instrumentFile);
        snprintf(path, sizeof(path), "/Projects/%s/instruments/instrument_%02d.mti", name, i + 1);
        if (!writeWholeFile(path, &instrumentFile, sizeof(instrumentFile)))
            return false;
        uint32_t size = makeWav(i);
        snprintf(path, sizeof(path), cProjectsSamplesFilesFormat, "/Projects", name, i + 1);
        if (!writeWholeFile(path, wavFile, size))
            return false;
    }

    static Sequencer::strPattern pattern;
    static const uint8_t tracksUsed[kTestPatterns] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0xFF };
    for (int p = 0; p < kTestPatterns; p++)
    {
        sequencer.clearPattern(&pattern);
        for (int t = 0; t < kAllTracks; t++)
            pattern.track[t].length = kTestSteps - 1;
        switch (p)
        {
            case 0: makeInstrumentPattern(pattern, 0); break;
            case 1: makeInstrumentPattern(pattern, kInstLowPass); break;
            case 2: makeFxPattern(pattern, 0); break;
            case 3: makeFxPattern(pattern, 16); break;
            case 4: makePairs(pattern); break;
            case 5: makeNotes(pattern); break;
            case 6: makeGlobals(pattern); break;
            default: makeSpeeds(pattern); break;
        }
        snprintf(path, sizeof(path), cProjectsPatternFileFormat, "/Projects", name, p + 1);
        if (!writePatternFile(path, &pattern))
        {
            yiphopLog("test project: cannot write %s\n", path);
            return false;
        }
    }

    // The song ends with pattern 1 again: what the pattern break goes on to.
    static strMtProject project;
    getDefaultProject(&project);
    memset(project.song.playlist, 0, sizeof(project.song.playlist));
    for (int i = 0; i <= kTestPatterns; i++)
        project.song.playlist[i] = (uint8_t)(1 + i % kTestPatterns);
    project.song.playlistPos = 0;
    strMtValues& v = project.values;
    v.globalTempo = kTestTempo;
    v.patternLength = kTestSteps;
    v.actualPattern = 1;
    memset(v.allPatternsBitmask, 0, sizeof(v.allPatternsBitmask));
    for (int p = 0; p < kTestPatterns; p++)
        v.allPatternsBitmask[p] = tracksUsed[p];
    v.delayFeedback = 50;
    v.delayTime = 250;
    v.reverb.size = 0.6f;
    v.projectNotSavedFlag = 0;
    if (!writeProjectFile(name, project))
        return false;

    yiphopLog("test project: wrote /Projects/%s (%d instruments, %d patterns of %d steps, %.0f BPM)\n",
              name, (int)kTestInstruments, kTestPatterns, kTestSteps, (double)kTestTempo);
    return true;
}
