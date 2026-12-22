#ifndef INTERFACE_PERFORMANCEMODE_H_
#define INTERFACE_PERFORMANCEMODE_H_

#include <inttypes.h>
#include "core/modulesBase.h"

#include "mtStructs.h"

#include "mtAudioEngine.h"

enum mtPerformanceMode
{
    mtPerformanceMaster,
    mtPerformanceFxes

};

//------------------------------------------------------------------------------

const uint8_t trackMasterModeCount = 2;

const char trackMasterLabels[trackMasterModeCount][5] = {
    "On",
    "Off",
};

// const char * const performanceLfoSpeedLabels[20] =
//{
//		"6",
//		"4",
//		"3",
//		"2",
//		"3/2",
//		"1",
//		"3/4",
//		"1/2",
//		"3/8",
//		"1/3",
//		"1/4",
//		"316",
//		"1/6",
//		"1/8",
//		"/12",
//		"/16",
//		"/24",
//		"/32",
//		"/48",
//		"/64"
//};

class cPerformanceMode : public ModuleBase
{

  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}
    virtual uint8_t getCurrentModeIdx() { return tracksPage; }
    virtual void hideControlsUnderMiniMenu()
    {
        dontClearPerformanceMode = 1;
        hideFxNames();
    }

    cPerformanceMode()
        : currentCCValueForTrack(),
          isCCToReceiveForTrack(),
          blankSpaceCover(-1),
          mode(mtPerformanceFxes),
          refreshMaster(1),
          refreshTrackState(1),
          refreshTrackPattern(1),
          performanceEditState(0),
          performanceEditPlace(0),
          tracksPage(0),
          dontClearPerformanceMode(0),
          fxValuesText(),
          trackPatternChange(),
          refreshBlinkingTrack(0),
          blinkInterval(0),
          blinkState(0) {}
    ~cPerformanceMode() {}

    uint8_t getTrackForButton(uint8_t button) const
    {
        return button + (tracksPage ? kSampleTracks : 0);
    }

    bool isButtonActiveOnCurrentPage(uint8_t button) const
    {
        return getTrackForButton(button) < getProjectMaxTracks();
    }

    //----------------------------------
    void setDefaultScreenFunct();
    void showMuteButtons(uint8_t state);

    void setPerformanceFxes();
    void lightUpPadBoard();
    bool turnOff();
    void turnOffAtEndOfPattern();
    void onMaxTracksChanged(uint8_t maxTracks);
    bool canPerformanceModeContinueAfterSwitchingTo(uint8_t button);

    void toggleTrackPerformanceState(uint8_t track);
    void refreshPerformanceValuesForTrack(uint8_t track, uint8_t place);
    void clearOtherFilterTypes(uint8_t track, uint8_t choosenType);

    uint8_t wasPatternChangedOnTrack(uint8_t track);

    void toggleEditState();
    void setProjectSaveFlags();
    //----------------------------------
    void showDefaultScreen();

    void showPerformanceMaster();
    void showPerformanceFxes();

    void showEditFrame(uint8_t place);
    void hideEditFrame(uint8_t place);

    void showPerformaceValue(uint8_t place);
    void showAllPerformanceValues();
    void showTracksState(uint8_t shiftPressed = 0);
    void showTracksPatterns();
    void showFxNames(uint8_t place);
    void hideFxNames();
    //----------------------------------

    void setFxValue(int value);

    void setPlaceNewFx(uint8_t place, uint8_t newFx);
    uint8_t fxAlredyTaken(uint8_t fx);
    // CC
    void refreshAllCC();
    uint8_t currentCCValueForSlot[12];
    bool isCCToReceiveForSlot[12];

    uint8_t currentCCValueForTrack[kMaxAllTracksInTrackers];
    bool isCCToReceiveForTrack[kMaxAllTracksInTrackers];

    //----------------------------------

    strMultiLabelData multiLabelData[12];
    strFrameData frameData;

    hControl bgLabel;
    hControl label[8];
    hControl textLabel[12];
    hControl value1Label[12];
    hControl blankSpaceCover;

    hControl frameControl;

    // typ trybu/ekranu
    uint8_t mode;
    uint8_t refreshMaster;
    uint8_t refreshTrackState;
    uint8_t refreshTrackPattern;

    uint8_t performanceEditState;
    uint8_t performanceEditPlace;
    uint8_t tracksPage;

    uint8_t dontClearPerformanceMode;

    //--------performance values
    // gui
    char fxValuesText[12][5][7];
    char trackPaternText[8][12]; // do labeli przyciskow pod ekranem

    // funct
    uint8_t trackPatternChange[kMaxAllTracksInTrackers]; // zarzazdanie pattern-trackami

    // blinkowanie na zmienianycnm tracku
    void blinkTrackUntilSwitch();
    void colorTracksLabel(uint8_t track, uint8_t state);

    uint8_t refreshBlinkingTrack;
    uint8_t blinkInterval;
    uint8_t blinkState;
};

extern cPerformanceMode performanceMode;

void cbkTurnOffPerformanceMode(void);
void cbkPerformancePlaybackModeToggle(void);

//#define FX_VALUE(x) PM->fxValues[x][PM->activeFxValues[x]]
//#define FX_VALUE(x) PM->placesTempValues[x]

#endif /* INTERFACE_INSTRUMENTEDITOR_H_ */
