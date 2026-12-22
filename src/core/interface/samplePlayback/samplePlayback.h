#ifndef INTERFACE_SAMPLEPLAYBACK_H_
#define INTERFACE_SAMPLEPLAYBACK_H_

#include <stddef.h>
#include <inttypes.h>
#include "core/modulesBase.h"

#include "mtSequencer.h"

#include "mtStructs.h"

#undef MAX_SELECT_NODES
#define MAX_SELECT_NODES 4

const char playModeFunctLabels[playModeCount][15] = {
    "1-Shot", "Forward Loop", "Backward Loop", "Pingpong Loop",
    "Slice",  "Beat Slice",   "Wavetable",     "Granular",

};

const uint8_t MAX_WAVETABLE_WINDOWS_COUNTER = 11;
const uint8_t MIN_WAVETABLE_WINDOWS_COUNTER = 5;

class cSamplePlayback : public ModuleBase
{

  public:
    enum ParamsCC
    {
        kWavetablePosition_GranularPosition = 16,
        kWavetableWindow_GranularPositionLength = 17,
        kGranularShape = 18,
        kGranularLoop = 19
    };

    static const int kNoTrack = -1;
    static const int kNoInstrument = -1;

    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}

    cSamplePlayback()
        : selectedPlace(6),
          refreshSpectrum(0),
          refreshPoints(0),
          refreshSlicePoints(0),
          currentAutoSlice(0),
          lastAutoSlice(0),
          refreshSpectrumProgress(0),
          playProgressValue(0),
          playProgressInSpectrum(0),
          loopDirection(0),
          refreshPlayProgressValue(0),
          playPitch(1.0),
          displayedTrack(kNoTrack),
          displayedInstrument(kNoInstrument),
          editorInstrument(NULL),
          lastSampleLength(0xFFFFFFFF),
          currentSeqState(0),
          lastSeqState(0),
          isPlayingSample(0),
          isPlayingWavetable(0),
          currentEnvelopeGranLen(0),
          lastEnvelopeGranLen(0),
          playNote(24),
          glidePreviewDif(0),
          seqReleaseFlag(0),
          startNoteStoppedSeq(0),
          loadedInstrumentType(0),
          wavetableWindowsCounter(11)
    {
        playModeListControl = -1;
        frameControl = -1;
        wtPositionCursor = -1;
        bgLabel = -1;

        editorInstrument = NULL;

        progressCursor = -1;
        granularCursor = -1;
        spectrumControl[0] = -1;
        spectrumControl[1] = -1;
        pointsControl = -1;
        slicePointsControl = -1;
        playModeListControl = -1; // was label[8] = { -1 } (one past the end)
        // popupLabel = -1;
        lastSampleLength = 0;
    }
    virtual ~cSamplePlayback() {}

    void showDefaultScreen();
    void showZoomValue();
    void showPlayModeList();
    void showTitleBar();
    void hideUselessControls();
    void resizeWaveforms();

    void setDefaultScreenFunct();
    void cancelPopups();

    void processPoints();
    void processSlicePoints();
    void showPreviewValue();
    void hidePreviewValue();

    char startPointValueText[9];
    char endPointValueText[9];
    char loopPoint1ValueText[9];
    char loopPoint2ValueText[9];
    char playTimeValueText[9];
    char equalSliceNumberText[8];
    void showStartPointValue();
    void showEndPointValue();
    void showLoopPoint1Value();
    void showLoopPoint2Value();
    void showSlicesSelectValue();
    void showSlicesAdjustValue();
    void showSlicesEqualNumberValue();
    void showSlicesPlayThruValue();

    void onEndTrackDisplay();
    void clearDisplayedTrack();

    void noteOnHandle(uint8_t channel, uint8_t note, uint8_t velocity, int16_t source);
    void noteOffHandle(uint8_t channel, uint8_t note, uint8_t velocity, int16_t source);

    void lightUpPadBoard();

    void hideLoopPoints();
    void showLoopPoints();

    void showWavetablePositionCursor();
    void hideWavetablePositionCursor();

    void selectCorrectPoints();

    void refreshLiveParams();
    void refreshGranularAutomation();
    void refreshWavetableAutomation();
    void refreshPreviewTimeLabel();

    void calcPlayProgressValue();
    void activateLabelsBorder();

    void showAutoSlicePopup();
    void setAutoSlicePopupFunct();

    void modEqualSliceNumber(int16_t val);
    void modSlicePlayThru(int16_t val);
    bool slice2ndScreenActive();

    void setDefault(uint8_t pos);
    void setDefaultStartPoint();
    void setDefaultLoopPoint1();
    void setDefaultLoopPoint2();
    void setDefaultEndPoint();
    void setDefaultZoom();
    void setDefaultSelectedSlice();
    void setDefaultEqualSliceNumber();
    void setDefaultWavetablePosition();
    void setDefaultWavetableWindow();
    void setDefaultGranularPosition();
    void setDefaultGranularLength();
    void setDefaultGranularShape();
    void setDefaultGranularLoop();

    void onControlChangeReceive(int param, int value);
    int getControlChangeDelta(ParamsCC param, int cc_value);
    void changeControlChangeParam(ParamsCC param, int delta);

    strFrameData frameData;

    strLabelData labelArrow;
    strLabelData labelDataMore;

    hControl label[8];
    hControl playModeListControl;
    hControl spectrumControl[2];
    hControl pointsControl;
    hControl slicePointsControl;
    hControl frameControl;
    hControl progressCursor;
    hControl granularCursor;
    hControl wtPositionCursor;
    hControl bgLabel;

    uint8_t selectedPlace;

    //----------------------------------
    // spectrum + points

    enum enOverwriteSliceSource
    {
        overvwriteAutoSlice,
        overwriteEqualSlice
    };

    uint8_t refreshSpectrum;
    uint8_t refreshPoints;
    uint8_t refreshSlicePoints;
    uint8_t currentAutoSlice;
    uint8_t lastAutoSlice;
    uint8_t overwriteSliceSource;

    uint8_t refreshSpectrumProgress;
    uint32_t playProgressValue;      // 0 - MAX_LEN_RECORD
    uint16_t playProgressInSpectrum; // 0 - 600
    uint8_t loopDirection;
    elapsedMicros refreshPlayProgressValue;
    float playPitch;
    bool sliceScreenMode2;
    int8_t displayedTrack;
    int16_t displayedInstrument;

    strInstrument* editorInstrument;
    uint32_t lastSampleLength;

    strZoomParams zoom;

    char zoomTextValue[7];

    char sliceSelectTextValue[11];
    char sliceAdjustTextValue[9];

    static strTrackerSpectrum spectrum[2];
    strTrackerPoints points;
    strSlicePoints slicePoints;

    wt_position_data_t wtPosition;

    strLineIndicatorSelection lineIndicatorSelection;

    //----------------------------------
    // lista play mode
    strList playModeList;

    void listPlayMode();

    char* playModeNames[playModeCount];

    //----------------------------------
    // odtwarzanie
    uint8_t currentSeqState;
    uint8_t lastSeqState;
    uint8_t isPlayingSample;
    uint8_t isPlayingWavetable;
    uint32_t currentEnvelopeWtPos;
    uint32_t lastEnvelopeWtPos;
    uint32_t currentEnvelopeGranPos;
    uint32_t lastEnvelopeGranPos;
    uint32_t currentEnvelopeGranLen;
    uint32_t lastEnvelopeGranLen;
    int8_t playNote;
    uint8_t glidePreviewDif;
    uint8_t seqReleaseFlag;
    uint8_t startNoteStoppedSeq;

    //----------------------------------
    // multisel
    select_node_t selectNodes[MAX_SELECT_NODES];

    void addNode(editFunct_t funct, uint8_t nodeNum);
    void removeNode(uint8_t nodeNum);
    void stepThroughNodes(int16_t value);
    void clearAllNodes();
    void cancelMultiFrame();
    //--------------------------------------
    uint8_t loadedInstrumentType;
    char wavetablePositionText[7];
    char wavetableWindowSizeText[7];
    void showWavetablePosition();
    void showWavetableWindowSize();
    uint16_t convertWavetableWindowsCounterToSize(uint8_t cnt);
    uint8_t convertWavetableWindowsSizeToCounter(uint16_t size);
    uint8_t wavetableWindowsCounter;
    uint8_t refreshWavetablePosition;

    void processWavetableCursor(uint32_t position);

    char granularPositionTextValue[15];
    char grainLengthTextValue[15];
    char shapeText[15];
    char loopTypeText[15];

    uint16_t granularPositionInSpectrum;
    float grainLengthMs;

    void showGranularPositionValue();
    void showGrainLengthValue();
    void showShapeText();
    void showLoopTypeText();

    float samplePosToTime(uint32_t pos);

    void formatTimeSeconds(char* destBuffer, size_t destBufferSize, float value);
};

extern cSamplePlayback samplePlayback;

#endif /* INTERFACE_SAMPLEPLAYBACK_H_ */
