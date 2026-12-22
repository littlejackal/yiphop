#ifndef INTERFACE_MASTERPARAMS_H_
#define INTERFACE_MASTERPARAMS_H_

#include <inttypes.h>
#include <string.h>
#include "cpp98.h"
#include "core/modulesBase.h"
#include "mtKeyboardManager.h"

#include "mtStructs.h"

#undef MAX_SELECT_NODES
#define MAX_SELECT_NODES 7

class cMasterParams : public ModuleBase
{

  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}

    virtual void hideControlsUnderMiniMenu();

    virtual uint8_t getCurrentModeIdx();

    cMasterParams()
        : displayType(masterValues),
          displayTypeBeforeMasterPress(masterValues),
          isSolo(0),
          soloTrack(-1),
          limiterSidechainVisibleTexts(),
          limiterSidechainVisibleValues(),
          limiterSidechainVisibleCount(kMaxLimiterSidechainItems),
          selectedPlace(0),
          sourceModuleButton(0),
          mode(0),
          editTrackNameMode(0),
          actualEditingTrackName(0)
    {
        { static const uint32_t init_[8][5] = {
        { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 },
    }; memcpy(levelBarColors, init_, sizeof(levelBarColors)); }
        //		label[8];
        //		barControl[8];
        //		editorInstrument;
        //		frameControl;
        //
        //		delayPingpongEnableList;
        //		delaySyncEnableList;
        //		delaySyncRateList;
    }
    virtual ~cMasterParams() {}

    //-----------------------------------------
    struct strTrackLevel;
    void showDefaultConfigScreen();
    void showMasterScreen();

    void changeSelectionInGroup(int16_t value, uint8_t groupNum);
    void shiftHandler();
    // master
    void showVolume();
    void showBassBoost();
    void showStereoBoost();
    void showSaturationType();
    // delay
    void showDelayScreen();
    void showDelayPingPongEnable();
    void showDelaySyncEnable();
    void showDelayRate();
    void showDelayFeedback();
    void showDelayTime();
    void showDelayFilterFrequency();
    // reverb
    void showReverbScreen();
    void showReverbSize();
    void showReverbDamp();
    void showReverbPredelay();
    void showReverbDiffusion();
    // limiter
    void showLimiterScreen();
    void showLimiterAttack();
    void showLimiterRelease();
    void showLimiterThreshold();
    void showLimiterGainReduce();
    void showLimiterSidechain();
    void rebuildLimiterSidechainList();
    uint8_t getEffectiveLimiterSidechain() const;
    uint8_t getLimiterSidechainVisibleIdx(uint8_t sidechainVal) const;
    void onMaxTracksChanged(uint8_t maxTracks);
    // EQ
    void showEqualizerScreen();
    void showEqualizerBand(uint8_t n);

    enum displayMode
    {
        masterValues,
        mixer,
        mixerDelayReverb
    };

    displayMode displayType;
    displayMode displayTypeBeforeMasterPress;

    enum
    {
        delayVolumeScreenPosition,
        reverbVolumeScreenPosition,
        dryMixVolumeScreenPosition,
        lineInVolumeScreenPosition,
        screenPositionCount
    };

    YIPHOP_STATIC_ASSERT(screenPositionCount <= 8, "screenPositionCount <= 8");

    enum
    {
        delayIsSolo = 10,
        reverbIsSolo,
        dryMixIsSolo,
        lineInIsSolo
    };

    uint8_t selectedPlaceDelay;
    uint8_t selectedPlaceReverb;
    uint8_t selectedPlaceLimiter;
    uint8_t selectedPlaceEqualizer;

    bool isDelayScreen;
    bool isDelayScreenBeforeMasterPress;
    bool isReverbScreen;
    bool isReverbScreenBeforeMasterPress;
    bool isLimiterScreen;
    bool isLimiterScreenBeforeMasterPress;
    bool isEqualizerScreen;
    bool isEqualizerScreenBeforeMasterPress;
    uint8_t selectedPlaceBeforeMasterPress;
    bool showMasterVolumeOnHold;
    // mixer
    void showMixerScreen();
    void showMixerDelayReverbScreen();
    void showLevelBar(uint8_t n, strTrackLevel* level);
    void showTrackVolumeBar(uint8_t n);
    void showDelayVolumeBar();
    void showReverbVolumeBar();
    void showDryMixVolumeBar();
    void showLineInVolumeBar();
    void showLineInDelaySend();
    void showLineInReverbSend();
    void switchScreen();
    void returnToScreen();
    void switchToMaster();
    void switchToMixer();
    void switchToMixerDelayReverb();
    void switchToDelayScreen();
    void switchToReverbScreen();
    void switchToLimiterScreen();
    void switchToEqualizerScreen();
    void calcLevel(strTrackLevel* level, float value);
    void resetLevel(strTrackLevel* level);
    void resetMixerLevels();
    void resetMixerDelayReverbLevels();
    void calcTrackLevel(uint8_t n);
    void calcDelayLevel();
    void calcReverbLevel();
    void calcDryMixLevel();
    void calcLineInLevel();

    void gainReduceHandler();

    float calcLevelDecybelValue(uint8_t val);

    struct strTrackLevel
    {
        strTrackLevel() : measureSum(0), measureCounter(0), timer(0), redColorTimer(0) {}

        float measureSum;
        uint8_t measureCounter;
        elapsedMicros timer;
        elapsedMillis redColorTimer;
        uint8_t value;
        uint8_t lastValue;

    } trackLevel[8], reverbLevel[2], delayLevel[2], dryMixLevel[2], lineInLevel[2];

    struct strGainReduction
    {
        strGainReduction() : measureSum(0), measureCounter(0) {}

        float measureSum;
        uint8_t measureCounter;
        float value;
        float lastValue;
    } gainReduce;

    uint8_t isSolo;
    int8_t soloTrack;
    char mixerLabel[8][7];
    char mixerVolumeLabel[8][12];
    char delayVolumeLabel[12];
    char reverbVolumeLabel[12];
    char dryMixVolumeLabel[12];
    char lineInVolumeLabel[12];
    char lineInDelaySendLabel[12];
    char lineInReverbSendLabel[12];

    bool trackIsEdited[8];
    bool ignoreMuteRelease[8];

    bool reverbIsEdited;
    bool ignoreMuteReleaseReverb;
    bool delayIsEdited;
    bool ignoreMuteReleaseDelay;
    bool dryMixIsEdited;
    bool ignoreMuteReleaseDryMix;
    bool lineInIsEdited;
    bool ignoreMuteReleaseLineIn;

    // menu

    //

    //-----------------------------------------

    void setMasterScreenFunct();
    void setDelayScreenFunct();
    // config
    void changeConfigGroupSelection(int16_t value);

    /*	//master
        void changeVolume(int16_t value);
        void changeReverbRoomSize(int16_t value);
        void changeReverbDamping(int16_t value);
        void changeLimiterAttack(int16_t value);
        void changeLimiterRelease(int16_t value);
        void changeLimiterTreshold(int16_t value);
        void changeBitDepth(int16_t value);*/
    // delay

    void changeDelayPingPongEnable(int16_t val, bool rollListOver = false);
    void changeDelaySyncEnable(int16_t val, bool rollListOver = false);
    void changeDelayRate(int16_t val, bool rollListOver = false);
    void changeDelayTime(int16_t val);
    void changeDelayFilterFrequency(int16_t val);
    void changeDelayFeedback(int16_t val);

    void setDefaultDelayPingPongEnable();
    void setDefaultDelaySyncEnable();
    void setDefaultDelayRate();
    void setDefaultDelayTime();
    void setDefaultDelayFilterFrequency();
    void setDefaultDelayFeedback();

    // reverb
    void changeReverbSize(int16_t val);
    void changeReverbDamp(int16_t val);
    void changeReverbPredelay(int16_t val);
    void changeReverbDiffusion(int16_t val);
    // equalizer
    void changeEqualizerBandAdjust(uint8_t n, int16_t val);

    // Mixer
    void changeTrackVolume(int16_t val, uint8_t track);
    void setDefaultTrackVolume(uint8_t track);
    // Mixer Delay Reverb
    void changeReverbVolume(int16_t val);
    void changeDelayVolume(int16_t val);
    void changeDryMixVolume(int16_t val);
    void changeLineInVolume(int16_t val);
    void changeLineInDelaySend(int16_t val);
    void changeLineInReverbSend(int16_t val);
    void setDefaultReverbVolume();
    void setDefaultDelayVolume();
    void setDefaultDryMixVolume();
    void setDefaultLineInVolume();
    void setDefaultLineInDelaySend();
    void setDefaultLineInReverbSend();

    void setDefaultReverbSize();
    void setDefaultReverbDamp();
    void setDefaultReverbPredelay();
    void setDefaultReverbDiffusion();

    // equalizer
    void setDefaultEqualizerBandAdjust(uint8_t n);

    void activateLabelsBorder();
    void refreshDelayFrame();
    void refreshReverbFrame();
    void refreshLimiterFrame();
    void refreshEqualizerFrame();

    void lightUpPadBoard();


    //----------------------------------

    strFrameData frameData;

    strList pingpongEnableData;
    strList syncEnableData;
    strList syncRateData;
    strList limiterSidechainData;

    strBarData barData[8];
    uint32_t levelBarColors[8][5];
    strList saturationListData;

    static const char* const delayPingPongEnable[2];

    static const char* const delaySyncEnable[2];

    static const char* const delaySyncRates[19];
    static const char* const limiterSidechainListTxt[11];


    static const uint8_t kMaxLimiterSidechainItems = LIMITER_SIDECHAIN_MAX + 1;
    const char* limiterSidechainVisibleTexts[kMaxLimiterSidechainItems];
    uint8_t limiterSidechainVisibleValues[kMaxLimiterSidechainItems];
    uint8_t limiterSidechainVisibleCount;

    hControl label[8];
    hControl barControl[8];
    hControl blankSpaceCover[3];

    hControl bgLabel;
    hControl frameControl;

    hControl delayPingpongEnableList;
    hControl delaySyncEnableList;
    hControl delaySyncRateList;
    hControl trackNameLabel[8];
    hControl trackVolumeBar[8];
    hControl limiterSidechainList;
    hControl saturationList;

    uint8_t selectedPlace;

    uint8_t sourceModuleButton;

    // typ trybu/ekranu
    uint8_t mode;

    strInstrument* editorInstrument;

    uint8_t editTrackNameMode;
    uint8_t actualEditingTrackName;
    //----------------------------------
    //----------------------------------

    char volumeVal[12];
    char delayFeedbackVal[4];
    char delayTimeVal[9];
    char delayFilterFreqVal[9];
    char bassBoostVal[4];
    char stereoBoostVal[4];

    char reverbSizeVal[4];
    char reverbDampVal[4];
    char reverbPredelayVal[4];
    char reverbDiffusionVal[4];

    char limitAttackVal[8];
    char limitReleaseVal[8];
    char limitThresholdVal[12];
    char gainReduceVal[12];

    char eqBandAdjustment[5][12];

    //----------------------------------

    uint8_t getListsActive();
    void setDataForLists(uint8_t listNum, uint8_t max);
    void listDataForLists(uint8_t listNum, uint8_t nameNum, const char* names);

    void processChangeInGroup0();
    void processChangeInGroup1();
    void processChangeInGroup2();
    void processChangeInGroup3();
    void chainProcessChange(uint8_t groupNum, uint8_t forceProcess);

    void resizeToDefaultConfig();
    void resizeToDefaultMaster();
    void resizeBarControl(displayMode val);
    void resizeToSmallConfig(uint8_t labelIdx);

    void showGeneralSubmenus(uint8_t listPosition);
    void showMidiSubmenus(uint8_t listPosition);

    void showPatternDividers(uint8_t listPosition);
    void showBrightnessLevels(uint8_t listPosition);

    void showClockIn(uint8_t listPosition);
    void showClockOut(uint8_t listPosition);
    void showTransportIn(uint8_t listPosition);
    void showTransportOut(uint8_t listPosition);
    void showCCouts(uint8_t listPosition);
    void showCCnumber(uint8_t listPosition);
    void showMidiNotesFrom(uint8_t listPosition);
    void showMidiNotesChannels(uint8_t listPosition);

    void changeLabelText(uint8_t labelIdx, const char* text);

    // nzawy trackow
    void editTrackName(uint8_t button);
    void setKeyboardExportFunctions();
    void showKeyboardExport();
    void showEditTracksNamesMode();

    float localDelayLevel[2];
    float localReverbLevel[2];
    float localLineInLevel[2];
    float localDryMixLevel[2];

    bool refreshVolumeFromCC[12];
    void refreshAllTracksMixerVolume();
    void refreshOtherMixerVolume();

    void hideControlUnderMenu();
};

extern cMasterParams masterParams;

// yiphop: the host's output level was changed outside yiphop (apanel):
// take it as the master volume (0..100) without setting the level again.
void masterParamsVolumeFromHost(uint8_t volume);

#endif /* INTERFACE_MASTERPARAMS_H_ */
