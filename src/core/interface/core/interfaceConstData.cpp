#include <string>
#include <inttypes.h>
#include "interfaceDefs.h"

#include "SdPaths.h"
#include "SdTextFile.h"
#include "TrackerImpl.h"
#include "cr_section_macros.h"
#include "interfaceFxDesc.h"

#include <cstdio>

const uint8_t InterfaceGlobals::fxIDs[FX_COUNT] = {
        Sequencer::strFxConsts::FX_TYPE_NONE,
        Sequencer::strFxConsts::FX_TYPE_OFF,
        Sequencer::strFxConsts::FX_TYPE_VOLUME,
        Sequencer::strFxConsts::FX_TYPE_PANNING,
        Sequencer::strFxConsts::FX_TYPE_MICROTUNING,
        Sequencer::strFxConsts::FX_TYPE_GLIDE,
        Sequencer::strFxConsts::FX_TYPE_TEMPO,
        Sequencer::strFxConsts::FX_TYPE_SWING,
        Sequencer::strFxConsts::FX_TYPE_MICROMOVE,
        Sequencer::strFxConsts::FX_TYPE_GATE_LENGTH,
        Sequencer::strFxConsts::FX_TYPE_CHANCE,
        Sequencer::strFxConsts::FX_TYPE_ROLL,
        Sequencer::strFxConsts::FX_TYPE_ARP,
        Sequencer::strFxConsts::FX_TYPE_RANDOM_NOTE,
        Sequencer::strFxConsts::FX_TYPE_RANDOM_INSTRUMENT,
        Sequencer::strFxConsts::FX_TYPE_RANDOM_VALUE,
        Sequencer::strFxConsts::FX_TYPE_RANDOM_VOLUME,
        Sequencer::strFxConsts::FX_TYPE_REVERSE_PLAYBACK,
        Sequencer::strFxConsts::FX_TYPE_POSITION,
        Sequencer::strFxConsts::FX_TYPE_SAMPLE_SLICE,
        Sequencer::strFxConsts::FX_TYPE_VOLUME_LFO,
        Sequencer::strFxConsts::FX_TYPE_PANNING_LFO,
        Sequencer::strFxConsts::FX_TYPE_FILTER_LFO,
        Sequencer::strFxConsts::FX_TYPE_POSITION_LFO,
        Sequencer::strFxConsts::FX_TYPE_FINETUNE_LFO,
        Sequencer::strFxConsts::FX_TYPE_OVERDRIVE,
        Sequencer::strFxConsts::FX_TYPE_FILTER_LOWPASS,
        Sequencer::strFxConsts::FX_TYPE_FILTER_BANDPASS,
        Sequencer::strFxConsts::FX_TYPE_FILTER_HIGHPASS,
        Sequencer::strFxConsts::FX_TYPE_DELAY_SEND,
        Sequencer::strFxConsts::FX_TYPE_REVERB_SEND,
        Sequencer::strFxConsts::FX_TYPE_BIT_DEPTH,
        Sequencer::strFxConsts::FX_TYPE_TUNE,
        Sequencer::strFxConsts::FX_TYPE_SLIDE_UP,
        Sequencer::strFxConsts::FX_TYPE_SLIDE_DOWN,
        Sequencer::strFxConsts::FX_TYPE_AMP_ENV,
        Sequencer::strFxConsts::FX_TYPE_FILTER_ENV,
        Sequencer::strFxConsts::FX_TYPE_GRANULAR_LENGTH,
        Sequencer::strFxConsts::FX_TYPE_SEND_CC_A,
        Sequencer::strFxConsts::FX_TYPE_SEND_CC_B,
        Sequencer::strFxConsts::FX_TYPE_SEND_CC_C,
        Sequencer::strFxConsts::FX_TYPE_SEND_CC_D,
        Sequencer::strFxConsts::FX_TYPE_SEND_CC_E,
        Sequencer::strFxConsts::FX_TYPE_SEND_CC_F,
        Sequencer::strFxConsts::FX_TYPE_MIDI_CHORD,
        Sequencer::strFxConsts::FX_TYPE_BREAK_PATTERN,

    };
const char InterfaceGlobals::rndFxName[FX_NAME_SIZE + 4] = "Random Fx";
const char InterfaceGlobals::fxNames[FX_COUNT][FX_NAME_SIZE + 4] = { "- - None",
                                                                  "! - Off",
                                                                  "V - Volume/Velocity",
                                                                  "P - Panning",
                                                                  "M - Micro-tune/Pitchbend",
                                                                  "G - Glide",
                                                                  "T - Tempo",
                                                                  "I - Swing",
                                                                  "m - Micro-move",
                                                                  "q - Gate Length",
                                                                  "C - Chance",
                                                                  "R - Roll",
                                                                  "A - Arp",
                                                                  "n - Random Note",
                                                                  "i - Random Instrument",
                                                                  "x - Random FX value",
                                                                  "v - Random Volume",
                                                                  "r - Reverse Sample Playback",
                                                                  "p - Position",
                                                                  "S - Slice",
                                                                  "g - Volume LFO",
                                                                  "h - Panning LFO",
                                                                  "j - Filter LFO",
                                                                  "k - Position LFO",
                                                                  "l - Finetune LFO",
                                                                  "D - Overdrive",
                                                                  "L - Low-pass",
                                                                  "B - Band-pass",
                                                                  "H - High-pass",
                                                                  "s - Delay Send",
                                                                  "t - Reverb Send",
                                                                  "E - Bit Depth",
                                                                  "U - Tune",
                                                                  "F - Slide up",
                                                                  "J - Slide down",
                                                                  "w - WT Volume Env",
                                                                  "y - WT Filter Env",
                                                                  "z - Granular Length",
                                                                  "a - CC A",
                                                                  "b - CC B",
                                                                  "c - CC C",
                                                                  "d - CC D",
                                                                  "e - CC E",
                                                                  "f - CC F",
                                                                  "0 - MIDI Chord",
                                                                  "x - Break pattern" };
const char InterfaceGlobals::fxShortNames[FX_COUNT][FX_NAME_SIZE + 4] = { "None",
                                                                       "Off",
                                                                       "Volume",
                                                                       "Panning",
                                                                       "Micro-tune",
                                                                       "Glide",
                                                                       "Tempo",
                                                                       "Swing",
                                                                       "Micro-move",
                                                                       "Gate Length",
                                                                       "Chance",
                                                                       "Roll",
                                                                       "Arp",
                                                                       "Rnd Note",
                                                                       "Rnd Instrument",
                                                                       "Rnd FX value",
                                                                       "Rnd Volume",
                                                                       "Rev Playback",
                                                                       "Position",
                                                                       "Slice",
                                                                       "Vol LFO",
                                                                       "Pan LFO",
                                                                       "Filt LFO",
                                                                       "Pos LFO",
                                                                       "F.tune LFO",
                                                                       "Overdrive",
                                                                       "Low-pass",
                                                                       "Band-pass",
                                                                       "High-pass",
                                                                       "Delay Send",
                                                                       "Reverb Send",
                                                                       "Bit Depth",
                                                                       "Tune",
                                                                       "Slide up",
                                                                       "Slide down",
                                                                       "WT Vol Env",
                                                                       "WT Filt Env",
                                                                       "Gran Length",
                                                                       "CC A",
                                                                       "CC B",
                                                                       "CC C",
                                                                       "CC D",
                                                                       "CC E",
                                                                       "CC F",
                                                                       "MIDI Chord",
                                                                       "Break pattern" };
const char* const InterfaceGlobals::ptrAllFxNames[FX_COUNT + 1] = {
        rndFxName,       &fxNames[0][0],  &fxNames[1][0],  &fxNames[2][0],  &fxNames[3][0],
        &fxNames[4][0],  &fxNames[5][0],  &fxNames[6][0],  &fxNames[7][0],  &fxNames[8][0],
        &fxNames[9][0],  &fxNames[10][0], &fxNames[11][0], &fxNames[12][0], &fxNames[13][0],
        &fxNames[14][0], &fxNames[15][0], &fxNames[16][0], &fxNames[17][0], &fxNames[18][0],
        &fxNames[19][0], &fxNames[20][0], &fxNames[21][0], &fxNames[22][0], &fxNames[23][0],
        &fxNames[24][0], &fxNames[25][0], &fxNames[26][0], &fxNames[27][0], &fxNames[28][0],
        &fxNames[29][0], &fxNames[30][0], &fxNames[31][0], &fxNames[32][0], &fxNames[33][0],
        &fxNames[34][0], &fxNames[35][0], &fxNames[36][0], &fxNames[37][0], &fxNames[38][0],
        &fxNames[39][0], &fxNames[40][0], &fxNames[41][0], &fxNames[42][0],
        &fxNames[43][0], &fxNames[44][0], &fxNames[45][0]
    };
const char* const InterfaceGlobals::ptrAllFxNamesShort[FX_COUNT + 1] = {
        rndFxName,
        &fxShortNames[0][0],
        &fxShortNames[1][0],
        &fxShortNames[2][0],
        &fxShortNames[3][0],
        &fxShortNames[4][0],
        &fxShortNames[5][0],
        &fxShortNames[6][0],
        &fxShortNames[7][0],
        &fxShortNames[8][0],
        &fxShortNames[9][0],
        &fxShortNames[10][0],
        &fxShortNames[11][0],
        &fxShortNames[12][0],
        &fxShortNames[13][0],
        &fxShortNames[14][0],
        &fxShortNames[15][0],
        &fxShortNames[16][0],
        &fxShortNames[17][0],
        &fxShortNames[18][0],
        &fxShortNames[19][0],
        &fxShortNames[20][0],
        &fxShortNames[21][0],
        &fxShortNames[22][0],
        &fxShortNames[23][0],
        &fxShortNames[24][0],
        &fxShortNames[25][0],
        &fxShortNames[26][0],
        &fxShortNames[27][0],
        &fxShortNames[28][0],
        &fxShortNames[29][0],
        &fxShortNames[30][0],
        &fxShortNames[31][0],
        &fxShortNames[32][0],
        &fxShortNames[33][0],
        &fxShortNames[34][0],
        &fxShortNames[35][0],
        &fxShortNames[36][0],
        &fxShortNames[37][0],
        &fxShortNames[38][0],
        &fxShortNames[39][0],
        &fxShortNames[40][0],
        &fxShortNames[41][0],
        &fxShortNames[42][0],
        &fxShortNames[43][0],
        &fxShortNames[44][0],
        &fxShortNames[45][0]
    };
const char* const* const InterfaceGlobals::ptrFxNames = &ptrAllFxNames[1];

namespace
{
__NOINIT(EXTERNAL_RAM) char s_fxHintBuf[640];
int16_t s_lastLoadedFxId = -1;
uint32_t s_lastMountGen = 0;
} // namespace

char* InterfaceGlobals::fxDescPtr(int16_t id)
{
    if (id < 0 || id >= FX_COUNT)
    {
        return const_cast<char*>("");
    }

    uint32_t mountGen = SdPaths::mountGeneration();
    if (id == s_lastLoadedFxId && mountGen == s_lastMountGen)
    {
        return s_fxHintBuf;
    }

    s_fxHintBuf[0] = '\0';

    TrackerImpl* tracker = TrackerImpl::getInstance();
    Platform* platform = (tracker != NULL) ? tracker->getPlatform() : NULL;
    FileSystem* fs = (platform != NULL) ? platform->getFileSystem() : NULL;

    if (fs != NULL && fs->isSdCardInserted())
    {
        std::string path = SdPaths::textDir(fs) + "/fx_hints.txt";
        const char* baseKey = fxHintKeys[id];
        bool loaded = false;

        if (!loaded)
        {
            SdTextFile::readSection(fs, path.c_str(), baseKey, s_fxHintBuf, sizeof(s_fxHintBuf));
        }
    }

    s_lastLoadedFxId = id;
    s_lastMountGen = mountGen;
    return s_fxHintBuf;
}
