// yiphop: writes a synthetic project made to load the system as much as the
// Tracker allows, for profiling (not for listening): every step of all 8
// tracks plays a note, the 48 instruments cycle through the granular,
// wavetable, slice and looping engines with the filter, overdrive, bit
// crusher, sends and every envelope and LFO on, the steps carry the
// per-voice LFO, roll and slide effects, and the song switches between
// patterns at a high tempo. Run by the undocumented --make-stress-project.
//
// The files go through the same writers as a saved project (headers, byte
// order, CRC), in the Tracker (Original) layout: project.mt, patterns/,
// instruments/*.mti and samples/*.wav. The samples are generated here.

#include "fileManager.h"
#include "fileManagerDefs.h"
#include "mtSequencer.h"
#include "mtStructs.h"
#include "yiphopLog.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

extern Sequencer sequencer;

namespace
{
const int kStressPatterns = 4;
const int kStressSteps = 64;
const uint32_t kSampleFrames = 65536; // 32 wavetable windows of 2048
const float kStressTempo = 400.0f;

// The effects that cost the engine per voice or per step.
const uint8_t kStressFx[] = {
    Sequencer::strFxConsts::FX_TYPE_ROLL,          Sequencer::strFxConsts::FX_TYPE_FILTER_LFO,
    Sequencer::strFxConsts::FX_TYPE_VOLUME_LFO,    Sequencer::strFxConsts::FX_TYPE_PANNING_LFO,
    Sequencer::strFxConsts::FX_TYPE_POSITION_LFO,  Sequencer::strFxConsts::FX_TYPE_FINETUNE_LFO,
    Sequencer::strFxConsts::FX_TYPE_SLIDE_UP,      Sequencer::strFxConsts::FX_TYPE_ARP,
    Sequencer::strFxConsts::FX_TYPE_GLIDE,         Sequencer::strFxConsts::FX_TYPE_RANDOM_NOTE,
    Sequencer::strFxConsts::FX_TYPE_OVERDRIVE,     Sequencer::strFxConsts::FX_TYPE_BIT_DEPTH,
    Sequencer::strFxConsts::FX_TYPE_FILTER_BANDPASS, Sequencer::strFxConsts::FX_TYPE_REVERSE_PLAYBACK,
    Sequencer::strFxConsts::FX_TYPE_MICROTUNING,   Sequencer::strFxConsts::FX_TYPE_SLIDE_DOWN,
};
const int kStressFxCount = (int)(sizeof(kStressFx) / sizeof(kStressFx[0]));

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

// A mono 16-bit 44.1 kHz WAV: a detuned saw with noise, its pitch and mix
// set by the instrument number, so no two are alike.
uint8_t wavFile[44 + kSampleFrames * 2];

void makeWav(int idx)
{
    uint8_t* h = wavFile;
    memcpy(h, "RIFF", 4);
    putLe32(h + 4, 36 + kSampleFrames * 2);
    memcpy(h + 8, "WAVEfmt ", 8);
    putLe32(h + 16, 16);
    putLe16(h + 20, 1);
    putLe16(h + 22, 1);
    putLe32(h + 24, 44100);
    putLe32(h + 28, 44100 * 2);
    putLe16(h + 32, 2);
    putLe16(h + 34, 16);
    memcpy(h + 36, "data", 4);
    putLe32(h + 40, kSampleFrames * 2);

    uint32_t noise = 0x12345678u + (uint32_t)idx * 7919u;
    double step = (55.0 * (1 + idx % 12)) / 44100.0;
    double phase = 0.0, phase2 = 0.0;
    int noiseMix = idx % 4;
    for (uint32_t i = 0; i < kSampleFrames; i++)
    {
        phase += step;
        phase2 += step * 1.01;
        if (phase >= 1.0)
            phase -= 1.0;
        if (phase2 >= 1.0)
            phase2 -= 1.0;
        noise = noise * 1664525u + 1013904223u;
        double v = (phase - 0.5) + (phase2 - 0.5) + noiseMix * ((double)(noise >> 16) / 65536.0 - 0.5) / 2.0;
        int s = (int)(v * 12000.0);
        s = s > 32767 ? 32767 : (s < -32768 ? -32768 : s);
        putLe16(wavFile + 44 + i * 2, (uint32_t)(uint16_t)(int16_t)s);
    }
}

void makeInstrument(int idx, strInstrument& in)
{
    in = defaultInstrumentParams;
    in.isActive = 1;
    snprintf(in.sample.file_name, sizeof(in.sample.file_name), "stress%02d", idx + 1);
    in.sample.length = kSampleFrames;
    in.sample.address = (int16_t*)0;

    static const uint8_t modes[4] = { playModeGranular, playModeWavetable, playModeSlice,
                                      playModePingpong };
    in.playMode = modes[idx % 4];
    if (in.playMode == playModeWavetable)
    {
        in.sample.type = mtSampleTypeWavetable;
        in.sample.wavetable_window_size = 2048;
        in.sample.wavetableWindowNumber = kSampleFrames / 2048;
        in.envelope[envWtPos].enable = strInstrument::kEnvEnableWtPosBit;
    }
    else if (in.playMode == playModeGranular)
    {
        in.envelope[envGranLen].enable = strInstrument::kEnvEnableGranLenBit;
        in.envelope[envGranPos].enable = 1;
    }
    else if (in.playMode == playModeSlice)
    {
        in.sliceNumber = 16;
        for (int i = 0; i < 16; i++)
            in.slices[i] = (uint16_t)(i * (MAX_16BIT / 16));
    }
    in.loopPoint1 = MAX_16BIT / 4;
    in.loopPoint2 = MAX_16BIT / 2;

    // Every envelope on: the amplitude one as an envelope, the rest as LFOs.
    for (int e = 0; e < envMax; e++)
    {
        if (e != envWtPos)
            in.envelope[e].enable = 1;
        in.envelope[e].loop = e == envAmp ? 0 : 1;
        in.lfo[e].speed = (uint8_t)(4 + (idx + e) % 12);
        in.lfo[e].amount = 0.5f;
    }

    in.filterEnable = 1;
    in.filterType = (uint8_t)(idx % 3);
    in.cutOff = 0.4f;
    in.resonance = 3.0f;
    in.overdrive = 40;
    in.bitDepth = 10;
    in.delaySend = 60;
    in.reverbSend = 60;
    in.glide = 200;
    in.panning = (int16_t)(10 + (idx * 13) % 80);
    in.volume = 50;
}

void makePattern(int p, Sequencer::strPattern& patt)
{
    sequencer.clearPattern(&patt);
    for (int t = 0; t < kSampleTracks; t++)
    {
        Sequencer::strPattern::strTrack& track = patt.track[t];
        track.length = kStressSteps - 1;
        for (int s = 0; s < kStressSteps; s++)
        {
            Sequencer::strPattern::strTrack::strStep& step = track.step[s];
            int k = p * 131 + t * 17 + s;
            step.note = (int8_t)(36 + (k * 7) % 48);
            step.instrument = (uint8_t)((t * 6 + s + p) % kSampleInstrumentsCount);
            for (int f = 0; f < Sequencer::kStepFxSlots; f++)
            {
                uint8_t type = kStressFx[(k + f * 5) % kStressFxCount];
                int16_t max = sequencer.getFxMax(type);
                step.fx[f].type = type;
                step.fx[f].value = (uint8_t)(max > 1 ? 1 + (k + f) % max : max);
            }
        }
    }
}
} // namespace

// The next two are shared with the MIDI project (fileManagerMidiProject.cpp).
bool cFileManager::makeProjectFolders(const char* name)
{
    static char path[PATCH_SIZE];
    static const char* const dirs[3] = { "patterns", "instruments", "samples" };
    snprintf(path, sizeof(path), "/Projects/%s", name);
    if (fileSystem->exists(path))
    {
        yiphopLog("generated project: %s exists; remove it first\n", path);
        return false;
    }
    if (!fileSystem->exists("/Projects")) // a new data folder has none
        fileSystem->mkdir(0, "/Projects");
    for (int i = -1; i < 3; i++)
    {
        if (i < 0)
            snprintf(path, sizeof(path), "/Projects/%s", name);
        else
            snprintf(path, sizeof(path), "/Projects/%s/%s", name, dirs[i]);
        if (!fileSystem->mkdir(0, path))
        {
            yiphopLog("generated project: cannot create %s\n", path);
            return false;
        }
    }
    return true;
}

bool cFileManager::writeProjectFile(const char* name, strMtProject& project)
{
    static char path[PATCH_SIZE];
    static strProjectFile projectFile;
    static char savedName[PROJECT_NAME_SIZE];
    static char savedPath[PATCH_SIZE];
    memcpy(savedName, currentProjectName, sizeof(savedName));
    memcpy(savedPath, currentProjectPatch, sizeof(savedPath));
    strncpy(currentProjectName, name, PROJECT_NAME_SIZE - 1);
    currentProjectName[PROJECT_NAME_SIZE - 1] = 0;
    strcpy(currentProjectPatch, "/Projects");
    memset(&projectFile, 0, sizeof(projectFile));
    writeProjectFileToFileStruct(&project, &projectFile);
    memcpy(currentProjectName, savedName, sizeof(savedName));
    memcpy(currentProjectPatch, savedPath, sizeof(savedPath));
    snprintf(path, sizeof(path), cProjectFileInProjectsFormat, "/Projects", name);
    if (!writeWholeFile(path, &projectFile, sizeof(projectFile)))
        return false;
    return true;
}

bool cFileManager::writeStressProject(const char* name)
{
    static char path[PATCH_SIZE];
    if (!makeProjectFolders(name))
        return false;

    static strInstrumentFile instrumentFile;
    static strInstrument instrument;
    for (int i = 0; i < kSampleInstrumentsCount; i++)
    {
        makeInstrument(i, instrument);
        memset(&instrumentFile, 0, sizeof(instrumentFile));
        writeInstrumentToFileStruct(&instrument, &instrumentFile);
        snprintf(path, sizeof(path), "/Projects/%s/instruments/instrument_%02d.mti", name, i + 1);
        if (!writeWholeFile(path, &instrumentFile, sizeof(instrumentFile)))
            return false;
        makeWav(i);
        snprintf(path, sizeof(path), cProjectsSamplesFilesFormat, "/Projects", name, i + 1);
        if (!writeWholeFile(path, wavFile, sizeof(wavFile)))
            return false;
    }

    static Sequencer::strPattern pattern;
    for (int p = 0; p < kStressPatterns; p++)
    {
        makePattern(p, pattern);
        snprintf(path, sizeof(path), cProjectsPatternFileFormat, "/Projects", name, p + 1);
        if (!writePatternFile(path, &pattern))
        {
            yiphopLog("stress project: cannot write %s\n", path);
            return false;
        }
    }

    // The project file: a new project's song and values, changed (not the
    // open project's, so the files are the same wherever they are made).
    static strMtProject project;
    getDefaultProject(&project);
    memset(project.song.playlist, 0, sizeof(project.song.playlist));
    for (int i = 0; i < 16; i++)
        project.song.playlist[i] = (uint8_t)(1 + i % kStressPatterns);
    project.song.playlistPos = 0;
    strMtValues& v = project.values;
    v.globalTempo = kStressTempo;
    v.patternLength = kStressSteps;
    v.actualPattern = 1;
    memset(v.allPatternsBitmask, 0, sizeof(v.allPatternsBitmask));
    for (int p = 0; p < kStressPatterns; p++)
        v.allPatternsBitmask[p] = 1;
    v.delayFeedback = 80;
    v.delayTime = 300;
    v.reverb.size = 0.9f;
    v.reverbVolume = 100;
    v.delayVolume = 100;
    v.limiterMode = limiterModeHard;
    for (int i = 0; i < 5; i++)
        v.eqBandAdjustment[i] = (i % 2) ? 0.5f : -0.5f;
    v.bassBoost = 50;
    v.stereoBoost = STEREO_BOOST_MAX / 2;
    v.antialiasingEnable = 1;
    v.projectNotSavedFlag = 0;

    if (!writeProjectFile(name, project))
        return false;

    yiphopLog("stress project: wrote /Projects/%s (%d instruments, %d patterns of %d steps, %.0f BPM)\n",
              name, (int)kSampleInstrumentsCount, kStressPatterns, kStressSteps, (double)kStressTempo);
    return true;
}

bool cFileManager::writeWholeFile(const char* path, const void* data, uint32_t size)
{
    fileSystem->remove(path);
    FileSystem::OpenResult opened = fileSystem->openFile(path, FileSystem::kWriteCreateNew);
    if (!opened.isOpen)
    {
        yiphopLog("generated project: cannot write %s\n", path);
        return false;
    }
    int32_t written = fileSystem->writeFile(data, size, opened.handle);
    fileSystem->closeFile(opened.handle);
    if (written != (int32_t)size)
    {
        yiphopLog("generated project: short write to %s\n", path);
        return false;
    }
    return true;
}
