

#include <stddef.h>
#include <inttypes.h>
#include "mtAudioEngine.h"
#include "mtSequencer.h"

#include "performanceFx.h"

#include "performanceEngine.h"

// INSTRUKCJA DODAWANIA FXa
// 1. Dodaj odpowiednią pozycje enuma w odpowiednim jego miejscu
// 2. Powiel blok tworzący obiekt dowolnego dzialającego juz fxa
// 3. W nowo utworzonym:
//	  - Pozmieniaj nazwy zmiennych/funkcji na odpowiednie
// 	  - Przypisz prawidlowe funkcje i parametry struktury
//    - przypisz wartosc enuma i nazwe do wyswietlania w interfejsie

// enum okreslajacy kolejnosic i ilosc efektow oraz niepowtarzalne id efektu
enum
{
    mtPerfFxNone,
    //------------------------- \/ ---
    mtPerfFxVolume,
    mtPerfPanning,
    mtPerfTune,
    mtPerfLowPass,
    mtPerfHighPass,
    mtPerfBandPass,
    mtPerfDelaySend,
    mtPerfReverbSend,
    mtPerfSamplePosition,
    mtPerfSampleEnd,
    mtPerfSamplePlayback,
    mtPerfVolumeLfoSpeed,
    mtPerfPanningLfoSpeed,
    mtPerfFinetuneLfoSpeed,
    mtPerfFilterfoSpeed,
    mtPerfGranWtfoSpeed,
    mtPerfStepStutter,
    mtPerfPatternPlayMode,
    mtPerfPatternLength,
    mtPerfBitDepth,
    mtPerfOverdrive,

    //--- dodwac efekty powyzej /\ ---
    performanceFxesCount
};

cPerformEngine performance(performanceFxesCount, performanceDataSource, performanceDataSourceCount);

//##################################################################################
//##################################################################################
//########## NONE ########################################################################
void noneSet(uint8_t track, int16_t value)
{
}
void noneClear(uint8_t track)
{
}
const fxSetup noneSetup = { -100, 100, NULL };

cPerformFx nonePerfFx(mtPerfFxNone, "", noneSet, noneClear, &noneSetup);

//########## VOLUME ########################################################################
void volumeSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeVolumePerformanceMode(value);
    }
    sequencer.setPerformanceMidiVolume(track, value);
}
void volumeClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endVolumePerformanceMode();
    }
    sequencer.setPerformanceMidiVolume(track, 0);
}
const fxSetup volumeSetup = { -100, 100, NULL };

cPerformFx volumePerfFx(mtPerfFxVolume, "Volume/Velocity", volumeSet, volumeClear, &volumeSetup);

//########## PANNING ########################################################################
void panningSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changePanningPerformanceMode(value);
    }
}
void panningClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endPanningPerformanceMode();
    }
}
const fxSetup panningSetup = { -100, 100, NULL };

cPerformFx panningPerfFx(mtPerfPanning, "Sample panning", panningSet, panningClear, &panningSetup);

//########## BIT DEPTH ######################################################################
void bitDepthSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeBitDepthPerformanceMode(value);
    }
}
void bitDepthClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endBitDepthPerformanceMode();
    }
}
const fxSetup bitDepthSetup = { -12, 12, NULL };

cPerformFx bitDepthPerfFx(mtPerfBitDepth,
                          "Sample bit depth",
                          bitDepthSet,
                          bitDepthClear,
                          &bitDepthSetup);

//########## OVERDRIVE ######################################################################
void overdriveSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeOverdrivePerformanceMode(value);
    }
}
void overdriveClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endOverdrivePerformanceMode();
    }
}
const fxSetup overdriveSetup = { -100, 100, NULL };

cPerformFx overdrivePerfFx(mtPerfOverdrive,
                           "Sample overdrive",
                           overdriveSet,
                           overdriveClear,
                           &overdriveSetup);

//########## TUNE ########################################################################
void tuneSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeTunePerformanceMode(value);
    }
    sequencer.setPerformanceMidiTune(track, value);
}
void tuneClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endTunePerformanceMode();
    }
    sequencer.setPerformanceMidiTune(track, 0);
}
const fxSetup tuneSetup = { -48, 48, NULL };

cPerformFx tunePerfFx(mtPerfTune, "Tune", tuneSet, tuneClear, &tuneSetup);

//########## FILTER ########################################################################
void lowPassSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeFilterTypePerformanceMode(1);
        instrumentPlayer[track].changeCutoffPerformanceMode(value);
    }
}
void highPassSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeFilterTypePerformanceMode(2);
        instrumentPlayer[track].changeCutoffPerformanceMode(value);
    }
}
void bandPassSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeFilterTypePerformanceMode(3);
        instrumentPlayer[track].changeCutoffPerformanceMode(value);
    }
}
void filterClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endCutoffPerformanceMode();
        instrumentPlayer[track].endFilterTypePerformanceMode();
    }
}
const fxSetup lowPassSetup = { -100, 100, NULL, 0, mtPerfHighPass, mtPerfBandPass };
const fxSetup highPassSetup = { -100, 100, NULL, 0, mtPerfLowPass, mtPerfBandPass };
const fxSetup bandPassSetup = { -100, 100, NULL, 0, mtPerfLowPass, mtPerfHighPass };

cPerformFx lowPassPerfFx(mtPerfLowPass, "Sample LP cutoff", lowPassSet, filterClear, &lowPassSetup);
cPerformFx highPassPerfFx(mtPerfHighPass,
                          "Sample HP cutoff",
                          highPassSet,
                          filterClear,
                          &highPassSetup);
cPerformFx bandPassPerfFx(mtPerfBandPass,
                          "Sample BP cutoff",
                          bandPassSet,
                          filterClear,
                          &bandPassSetup);

//########## DELAY ########################################################################
void delaySet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeDelaySendPerformanceMode(value);
    }
}
void delayClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endDelaySendPerformanceMode();
    }
}
const fxSetup delaySetup = { -100, 100, NULL };

cPerformFx delayPerfFx(mtPerfDelaySend, "Sample delay send", delaySet, delayClear, &delaySetup);

//########## REVERB ########################################################################
void reverbSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeReverbSendPerformanceMode(value);
    }
}
void reverbClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endReverbSendPerformanceMode();
    }
}
const fxSetup reverbSetup = { -100, 100, NULL };

cPerformFx reverbPerfFx(mtPerfReverbSend,
                        "Sample reverb snd",
                        reverbSet,
                        reverbClear,
                        &reverbSetup);

//########## SAMPLE POS ########################################################################
void samplePosSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changePositionPerformanceMode(value);
    }
}
void samplePosClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endPositionPerformanceMode();
    }
}
const fxSetup samplePosSetup = { -100, 100, NULL };

cPerformFx samplePosPerfFx(mtPerfSamplePosition,
                           "Sample position",
                           samplePosSet,
                           samplePosClear,
                           &samplePosSetup);

//########## SAMPLE END ########################################################################
void sampleEndSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeEndPointPerformanceMode(value);
    }
}
void sampleEndClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endEndPointPerformanceMode();
    }
}
const fxSetup sampleEndSetup = { -100, 100, NULL };

cPerformFx sampleEndPerfFx(mtPerfSampleEnd,
                           "Sample end",
                           sampleEndSet,
                           sampleEndClear,
                           &sampleEndSetup);

//########## SYNTH STUFF #############################################################


//########## SAMPLE PLAYBACK
//########################################################################
void samplePlaybackSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeSamplePlaybackPerformanceMode(value);
    }
}
void samplePlaybackClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endSamplePlaybackPerformanceMode();
    }
}
const char samplePlaybackPerfLabels[2][4] = { ">>>", "<<<" };
const fxSetup samplePlaybackSetup = { 0, 1, &samplePlaybackPerfLabels[0][0], 4 };

cPerformFx samplePlaybackPerfFx(mtPerfSamplePlayback,
                                "Sample playback",
                                samplePlaybackSet,
                                samplePlaybackClear,
                                &samplePlaybackSetup);

//########## VOLUME LFO SPEED
//########################################################################
void volumeLfoSpeedSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeAmpLfoRatePerformanceMode(value);
    }
}
void volumeLfoSpeedClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endAmpLfoRatePerformanceMode();
    }
}
const fxSetup volumeLfoSpeedSetup = { -CONSTRAIN_SPEED_AMP_ENVELOPE,
                                      CONSTRAIN_SPEED_AMP_ENVELOPE,
                                      NULL };

cPerformFx volumeLfoSpeedPerfFx(mtPerfVolumeLfoSpeed,
                                "Volume LFO speed",
                                volumeLfoSpeedSet,
                                volumeLfoSpeedClear,
                                &volumeLfoSpeedSetup);

//########## PANNING LFO SPEED
//########################################################################
void panningLfoSpeedSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changePanningLfoRatePerformanceMode(value);
    }
}
void panningLfoSpeedClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endPanningLfoRatePerformanceMode();
    }
}
const fxSetup panningLfoSpeedSetup = { -CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                       CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                       NULL };

cPerformFx panningLfoSpeedPerfFx(mtPerfPanningLfoSpeed,
                                 "Panning LFO speed",
                                 panningLfoSpeedSet,
                                 panningLfoSpeedClear,
                                 &panningLfoSpeedSetup);

//########## PITCH LFO SPEED
//########################################################################
void finetuneLfoSpeedSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeFinetuneLfoRatePerformanceMode(value);
    }
}
void finetuneLfoSpeedClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endFinetuneLfoRatePerformanceMode();
    }
}
const fxSetup finetuneLfoSpeedSetup = { -CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                        CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                        NULL };

cPerformFx finetuneLfoSpeedPerfFx(mtPerfFinetuneLfoSpeed,
                                  "Finetune LFO spd",
                                  finetuneLfoSpeedSet,
                                  finetuneLfoSpeedClear,
                                  &finetuneLfoSpeedSetup);

//########## FILTER LFO SPEED
//########################################################################
void filterLfoSpeedSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changeCutoffLfoRatePerformanceMode(value);
    }
}
void filterLfoSpeedClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endCutoffLfoRatePerformanceMode();
    }
}
const fxSetup filterLfoSpeedSetup = { -CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                      CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                      NULL };

cPerformFx filterLfoSpeedPerfFx(mtPerfFilterfoSpeed,
                                "Filter LFO speed",
                                filterLfoSpeedSet,
                                filterLfoSpeedClear,
                                &filterLfoSpeedSetup);

//########## GRAN/WT LFO SPEED
//########################################################################
void granWtLfoSpeedSet(uint8_t track, int16_t value)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].changePositionLfoRatePerformanceMode(value);
    }
}
void granWtLfoSpeedClear(uint8_t track)
{
    if (isSampleTrack(track))
    {
        instrumentPlayer[track].endPositionLfoRatePerformanceMode();
    }
}
const fxSetup granWtLfoSpeedSetup = { -CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                      CONSTRAIN_SPEED_OTHER_ENVELOPE,
                                      NULL };

cPerformFx granWtLfoSpeedPerfFx(mtPerfGranWtfoSpeed,
                                "Gran/Wt LFO speed",
                                granWtLfoSpeedSet,
                                granWtLfoSpeedClear,
                                &granWtLfoSpeedSetup);

//########## STEP REPEATER ########################################################################
void stepRepeaterSet(uint8_t track, int16_t value)
{
    sequencer.setStepRepeater(track, value);
}
void stepRepeaterClear(uint8_t track)
{
    sequencer.setStepRepeater(track, 0);
}
const char stutterPerfLabels[16][5] = {
    "Off", "16",  "12",  "8",   "6",   "4",   "3",    "2",
    "1",   "1/2", "1/3", "1/4", "1/6", "1/8", "1/12", "1/16",
};
const fxSetup stepRepeaterSetup = { Sequencer::strFxConsts::STUTTER_PERIOD_MIN,
                                    Sequencer::strFxConsts::STUTTER_PERIOD_MAX,
                                    &stutterPerfLabels[0][0],
                                    5 };

cPerformFx stepRepeaterPerfFx(mtPerfStepStutter,
                              "Step repeater",
                              stepRepeaterSet,
                              stepRepeaterClear,
                              &stepRepeaterSetup);

//########## PATTERN PLAY MODE
//########################################################################
void patternPlayModeSet(uint8_t track, int16_t value)
{
    sequencer.setPerformancePlayMode(track, value);
}
void patternPlayModeClear(uint8_t track)
{
    sequencer.setPerformancePlayMode(track, 0);
    sequencer.alignToGlobalPos(track);
}
const char patternPlayModePerfLabels[23][5] = {
    "Fwd", "Back", "Rnd", "C1",  "C2",  "C3",  "C4",  "C5",  "C6",  "C7",  "C8",  "C9",
    "C10", "C11",  "C12", "C13", "C14", "C15", "C16", "C17", "C18", "C19", "C20",
};
const fxSetup patternPlayModeSetup = { 0, 22, &patternPlayModePerfLabels[0][0], 5 };

cPerformFx patternPlayModePerfFx(mtPerfPatternPlayMode,
                                 "Pattern play mode",
                                 patternPlayModeSet,
                                 patternPlayModeClear,
                                 &patternPlayModeSetup);

//########## PATTERN LENGTH ########################################################################
void patternLengthSet(uint8_t track, int16_t value)
{
    sequencer.setPerformancePatternLengthFromFxVal(value);
}
void patternLengthClear(uint8_t track)
{
    sequencer.setPerformancePatternLengthFromFxVal(0);
}
const char patternLengthPerfLabels[9][4] = { "---", "1", "2", "4", "8", "16", "32", "64", "128" };
const fxSetup patternLengthSetup = { 0, 8, &patternLengthPerfLabels[0][0], 4, 0, 0, true };

cPerformFx patternLengthPerfFx(mtPerfPatternLength,
                               "Pattern length",
                               patternLengthSet,
                               patternLengthClear,
                               &patternLengthSetup);

//##########  ########################################################################

//##########  ########################################################################
