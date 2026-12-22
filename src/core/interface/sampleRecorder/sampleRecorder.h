#ifndef INTERFACE_SAMPLERECORDER_H_
#define INTERFACE_SAMPLERECORDER_H_

#include <algorithm>
#include <stddef.h>
#include <inttypes.h>
#include "core/modulesBase.h"
#include "mtKeyboardManager.h"
#include "mtStructs.h"

// Sources offered in the list. Projects store the source as the Tracker's
// numbering (cSampleRecorder::sourceType), which also has Radio and USB; those
// are not offered, and a project that selected one records from Line In.
const uint8_t sourceCount = 6;
const char* const ptrSourcesNamesLabels[sourceCount] = {
    // Short enough for the one-column list (the Tracker's "Line In (L)" is cropped).
    (char*)"Line L",  (char*)"Line R", (char*)"Line M",
    (char*)"Line St", (char*)"Mic LG", (char*)"Mic HG",
};

const uint8_t monitorCount = 2;
const char monitorNamesLabels[monitorCount][5] = {
    "On",
    "Off",
};

const uint8_t undoCount = 5;

struct strRecorderConfig
{
    uint8_t source;
    uint8_t gainLineIn;
    uint8_t gainMicLow;
    uint8_t gainMicHigh;
    uint8_t monitor;
};

const strRecorderConfig defaultRecorderConfig = { 0,
                                                  0,
                                                  0,
                                                  0,
                                                  1 };

struct strUndoCrop
{
    int16_t* address[SAMPLE_CHANNELS];
    uint32_t length;
    uint16_t startPoint;
    uint16_t endPoint;
};

#undef MAX_SELECT_NODES
#define MAX_SELECT_NODES 2

class Sgtl5000;

class cSampleRecorder : public ModuleBase
{

  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}
    virtual bool wasLastSwitchingSuccessfull() { return selectionWindowFlag == 0; }

    cSampleRecorder()
        : bgLabel(-1),
          blankSpaceCover(-1),
          monitorListSpaceCover(-1),
          unusedColumnsCover(-1),
          selectedPlace(0),
          currentScreen(0),
          spectrumTimerConstrains(100),
          levelBarColors(),
          refreshSpectrum(0),
          refreshSpectrumValue(0),
          refreshPoints(0),
          endPoint(MAX_16BIT),
          playProgressValue(0),
          playProgressInSpectrum(0),
          playInProgressFlag(0),
          refreshSpectrumProgress(0),
          loopDirection(0),
          playPitch(1.0),
          playProgresValueBackwardTim(0),
          changeSourceToMicTimer(0),
          changeSourceToMicFlag(0),
          recordInProgressFlag(0),
          cropCounter(0),
          measureSum(0),
          saveOrSaveloadFlag(0),
          forceSwitchModule(0),
          notEnoughInstrumentsFlag(0),
          notEnoughMemoryFlag(0),
          patternIsPlayingFlag(0),
          selectionWindowFlag(0),
          selectionWindowSaveFlag(0),
          fullMemoryDuringRecordFlag(0),
          fullMemoryWindowFlag(0),
          recorderMidiLastUsedInstrumentIndex(48),
          startRecordingOnPreRollEnd(false),
          waitForPreRollEnd(false),
          switchToMetronome(false),
          optionForMetronome(kOpenMetronomeConfig),
          isSwitchingFromMenu(true)
    {
        //		inActiveInstrumentsCount = 0;
        //		inActiveInstrumentIndex = 0;
        //		openedInstrFromActive = 0;
        //		openedInstrumentIndex = 0;

        for (int channel = 0; channel < SAMPLE_CHANNELS; channel++)
        {
            spectrumControl[channel] = -1;
        }
        playhead = -1;
        std::fill(label, label + 8, -1);
        frameControl = -1;
        sourceListControl = -1;
        monitorListControl = -1;
        levelBarControl = -1;
        gainBarControl = -1;
        pointsControl = -1;
    }
    virtual ~cSampleRecorder() {}

    void showDefaultScreen();
    void deactivateGui();
    void showZoomValue();
    void showSourceList();
    void showMonitorList();
    void handleStartupWithPopupAndMenu();

    void showEndPointValue();
    void showStartPointValue();
    void showRecTimeValue();
    void showPreviewValue();
    void hidePreviewValue();
    void showMetronomeColumn();

    void setDefaultScreenFunct();
    void setStopSeqFunctions();
    void setConfigScreenFunct();

    void processSpectrum1();
    void processPoints();
    void changeZoom(int16_t value);
    void changeMonitorSelection(int16_t value, bool rollListOver = false);
    void changeSourceSelection(int16_t value, bool rollListOver = false);

    void activateAudioInputSource(uint8_t source);

    void activateLabelsBorder();
    void refreshConfigLists();
    void refreshGain();
    void refreshMonitorState();

    void setPrevievFlag(uint8_t s);


    void noteOnHandle(uint8_t channel, uint8_t note, uint8_t velocity, int16_t source);
    void noteOffHandle(uint8_t channel, uint8_t note, uint8_t velocity, int16_t source);

    void calcPlayProgressValue();

    void listMonitor();

    void calcLevelBarVal();
    void calcGainBarVal();

    void drawLevelBar();
    void drawGainBar();

    void changeLevelBar();
    void changeGainBar(int16_t val);

    void setDefaultSource();
    void setDefaultGain();
    void setDefaultMonitorEnable();

    void setDefaultStartPoint();
    void setDefaultEndPoint();
    void setDefaultZoom();

    void showSaveHorizontalBar();
    void hideSaveHorizontalBar();
    // selection window
    void showSelectionWindow();
    void showSelectionNotEnoughInstruments();
    void showSelectionNotEnoughMemory();
    void showSelectionStopPattern();

    void showSelectionWindowSave();
    void showSelectionWindowFullMemory();

    void showSource();
    void showMonitor();
    void showGain();

    void addNode(editFunct_t funct, uint8_t nodeNum);
    void removeNode(uint8_t nodeNum);
    void stepThroughNodes(int16_t value);
    void clearAllNodes();
    void cancelMultiFrame();
    uint16_t calculateStartPointFromRecording();
    uint16_t calculateEndPointFromRecording();
    void resizeSpectrum();
    bool isChannelShown(int channel);
    void calculatePointsAfterRecording();
    bool isModuleSwitchingBlocked();
    void formatTimeSeconds(char* destBuffer, size_t destBufferSize, float value);
    class AvoidPopOnStart
    {
      public:
        void blockSoundOnStart();
        void tryUnblockSound();
        void tryUnblockSoundOnExit();

      private:
        void unblockSound();
        elapsedMillis timer;
        bool isStart;
    } avoidPopOnStart;

    enum sourceType
    {
        sourceTypeLineInL,
        sourceTypeLineInR,
        sourceTypeLineInM,
        sourceTypeLineInS,
        sourceTypeRadio,
        sourceTypeMicLG, // = tracker mini mic
        sourceTypeMicHG,
        sourceTypeUsbMix,
        sourceTypeUsbStereo
    };

    bool isLineInSource() const
    {
        return recorderConfig.source == sourceTypeLineInL ||
               recorderConfig.source == sourceTypeLineInR ||
               recorderConfig.source == sourceTypeLineInM ||
               recorderConfig.source == sourceTypeLineInS;
    }

    // Maps between the stored source (sourceType) and its row in the list.
    static uint8_t sourceToListRow(uint8_t source)
    {
        switch (source)
        {
            case sourceTypeLineInL: return 0;
            case sourceTypeLineInR: return 1;
            case sourceTypeLineInM: return 2;
            case sourceTypeMicLG: return 4;
            case sourceTypeMicHG: return 5;
            default: return 3; // Line In (stereo), also for Radio and USB
        }
    }

    static uint8_t listRowToSource(uint8_t row)
    {
        static const uint8_t sources[sourceCount] = { sourceTypeLineInL, sourceTypeLineInR,
                                                      sourceTypeLineInM, sourceTypeLineInS,
                                                      sourceTypeMicLG,   sourceTypeMicHG };
        return row < sourceCount ? sources[row] : (uint8_t)sourceTypeLineInS;
    }

    // A source yiphop cannot record from becomes Line In (stereo).
    static uint8_t supportedSource(uint8_t source) { return listRowToSource(sourceToListRow(source)); }

    bool isStereoSource() const
    {
        return recorderConfig.source == sourceTypeLineInS;
    }

    enum screenType
    {
        screenTypeConfig,
        screenTypeRecord,
        screenTypeKeyboard
    };

    enum saveType
    {
        saveTypeNormal = 1,
        saveTypeLoad
    };

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct enChangesLostSource
    {
        enum type
        {
            cancelFunct,
            switchModuleFunct
        };

        enChangesLostSource() : value_(0) {}
        enChangesLostSource(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        int value_;
    } changesLostSource;

    enum ConfigScreenColumns
    {
        UNUSED_COL1 = 1,
        UNUSED_COL2 = 2,
        METRONOME_COL = 3,
        LEVEL_COL = 4,
        GAIN_COL = 5,
        MONITOR_COL = 6
    };
    void setCurrentScreenType(screenType screenType);
    strFrameData frameData;

    //*********************************************
    hControl spectrumControl[SAMPLE_CHANNELS];
    hControl label[8];
    hControl frameControl;
    hControl sourceListControl;
    hControl monitorListControl;
    hControl levelBarControl;
    hControl gainBarControl;
    hControl pointsControl;
    hControl playhead;
    hControl bgLabel;
    hControl blankSpaceCover;
    hControl monitorListSpaceCover;
    hControl unusedColumnsCover;

    //*********************************************
    uint8_t keepInputMonitoring;
    uint8_t wasSampleMemoryOverwritten;

    uint8_t selectedPlace;
    uint8_t currentScreen;
    strRecorderConfig recorderConfig;
    uint32_t spectrumTimerConstrains;
    char recTimeValueText[9];
    char playTimeValueText[9];
    char startPointValueText[9];
    char endPointValueText[9];
    uint32_t levelBarColors[5];
    float recTimeValue;

    //----------------------------------
    // spectrum + punkty
    uint8_t refreshSpectrum;
    uint8_t refreshSpectrumValue;
    uint8_t refreshPoints;

    uint16_t startPoint;
    uint16_t endPoint;

    uint32_t playProgressValue;      // 0 - MAX_LEN_RECORD
    uint16_t playProgressInSpectrum; // 0 - 600
    elapsedMillis playProgresValueTim;
    elapsedMicros refreshPlayProgressValue;

    uint8_t playInProgressFlag;

    strZoomParams zoom;
    strSpectrumParams spectrumParams[SAMPLE_CHANNELS];

    char zoomTextValue[7];

    static strTrackerSpectrum spectrum[SAMPLE_CHANNELS];
    strTrackerPoints points;


    elapsedMillis refreshSpectrumTimer;

    strInstrument* editorInstrument;
    uint8_t refreshSpectrumProgress;
    uint8_t loopDirection;
    float playPitch;
    elapsedMicros playProgresValueBackwardTim;

    //----------------------------------
    // listy
    strList sourceList;
    strList monitorList;

    char* sourceNames[sourceCount];
    char* monitorNames[monitorCount];

    elapsedMillis changeSourceToMicTimer;
    uint8_t changeSourceToMicFlag;

    //----------------------------------
    // rec

    uint8_t recordInProgressFlag;
    strUndoCrop undo[undoCount];
    uint8_t cropCounter;

    //----------------------------------
    // bar
    uint8_t levelBarVal;
    uint8_t lastLevelBarVal;
    elapsedMicros levelBarTim;
    float measureSum;
    uint8_t levelBarMeasureCounter;
    uint8_t gainBarVal;
    elapsedMillis redColorTimer;

    int8_t firstFreeInstrumentSlotFound;
    uint8_t saveProgress;
    uint8_t saveOrSaveloadFlag;
    uint8_t forceSwitchModule;

    uint8_t notEnoughInstrumentsFlag;
    uint8_t notEnoughMemoryFlag;
    uint8_t patternIsPlayingFlag;

    uint8_t moduleToSwitch;
    uint8_t selectionWindowFlag;
    // selection window  - zapis
    uint8_t selectionWindowSaveFlag;

    uint8_t fullMemoryDuringRecordFlag;
    static void onFullMemory(void* context);
    uint8_t fullMemoryWindowFlag;

    char sourceName[8];
    char monitorVal[4];
    char gainVal[4];

    select_node_t selectNodes[MAX_SELECT_NODES];

    uint8_t globalLastUsedInstrumentIndex;
    uint8_t recorderMidiLastUsedInstrumentIndex;

    Sgtl5000* codec;
    FileSystem* fileSystem;
    bool startRecordingOnPreRollEnd;
    bool waitForPreRollEnd;
    bool switchToMetronome;
    uint32_t optionForMetronome;
    bool isSwitchingFromMenu;

    bool isMonitorListVisible() { return true; }
};

extern cSampleRecorder sampleRecorder;

#endif /* INTERFACE_SAMPLERECORDER_H_ */
