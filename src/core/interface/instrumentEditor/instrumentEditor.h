#ifndef INTERFACE_INSTRUMENTEDITOR_H_
#define INTERFACE_INSTRUMENTEDITOR_H_

#include <inttypes.h>
#include <string.h>
#include "core/modulesBase.h"

#include "mtStructs.h"

#include "mtSequencer.h"

#include <map>

enum mtInstrumentEditorMode
{
    mtInstEditModeParams,
    mtInstEditModeEnv,
    mtInstEditModeInstrSynth,
    mtInstEditModeMidi,
    mtInstEditModeCount
};

const uint8_t filterModeCount = 4;
const uint8_t ccNumbersCount = 131;

#undef MAX_SELECT_NODES
#define MAX_SELECT_NODES 8

class cInstrumentEditor : public ModuleBase
{
  public:
    enum SampleInstrumentParamsCC
    {
        kTune = 5,
        kFinetune = 3,
        kVolume = 7,
        kPanning = 10,
        kFiltertype = 9,
        kCutoff = 1,
        kResonance = 11,
        kOverdrive = 12,
        kBitDepth = 13,
        kReverbSend = 14,
        kDelaySend = 15,
        kVolumeAutomationType = 20,
        kVolumeAttack_ShapeLFO = 21,
        kVolumeDecay_SpeedLFO = 22,
        kVolumeSustain = 23,
        kVolumeRelease = 24,
        kVolumeAmount = 25,
        kPanningAutomationType = 26,
        kPanningAttack_ShapeLFO = 27,
        kPanningDecay_SpeedLFO = 28,
        kPanningSustain = 29,
        kPanningRelease = 30,
        kPanningAmount = 31,
        kCutoffAutomationType = 83,
        kCutoffAttack_ShapeLFO = 84,
        kCutoffDecay_SpeedLFO = 85,
        kCutoffSustain = 86,
        kCutoffRelease = 87,
        kCutoffAmount = 88,
        kWavetablePositionAutomationType = 102,
        kWavetablePositionAttack_ShapeLFO = 103,
        kWavetablePositionDecay_SpeedLFO = 104,
        kWavetablePositionSustain = 105,
        kWavetablePositionRelease = 106,
        kWavetablePositionAmount = 107,
        kGranularPositionAutomationType = 108,
        kGranularPositionAttack_ShapeLFO = 109,
        kGranularPositionDecay_SpeedLFO = 110,
        kGranularPositionSustain = 111,
        kGranularPositionRelease = 112,
        kGranularPositionAmount = 113,
        kFinetuneAutomationType = 114,
        kFinetuneAttack_ShapeLFO = 115,
        kFinetuneDecay_SpeedLFO = 116,
        kFinetuneSustain = 117,
        kFinetuneRelease = 118,
        kFinetuneAmount = 119
    };

    enum SynthInstrumentParamsCC
    {
        kMacro1 = 110,
        kMacro2 = 111,
        kMacro3 = 112,
        kMacro4 = 113,
        kMacro5 = 114,
        kMacro6 = 115,
        kSynthDelaySend = 116,
        kSynthReverbSend = 117,
        kSynthPanning = 118,
        kSynthGain = 119
    };

    std::map<SynthInstrumentParamsCC, int> macroCcIdToIdx;

    enum ValueChangeSource
    {
        kArrowButton = 0,
        kEncoder
    };

    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}
    virtual void hideControlsUnderMiniMenu();
    virtual uint8_t getCurrentModeIdx();

    cInstrumentEditor()
        : localActiveBarColors(),
          localInactiveBarColors(),
          mode(mtInstEditModeParams),
          selectedEnvelope(0),
          instSynthCCListPos(0),
          instListPos(0) {
        { static const uint8_t init_[mtInstEditModeCount] = { 0, 0, 1 }; memcpy(selectedPlace, init_, sizeof(selectedPlace)); }
        macroCcIdToIdx[kMacro1] = 0;
        macroCcIdToIdx[kMacro2] = 1;
        macroCcIdToIdx[kMacro3] = 2;
        macroCcIdToIdx[kMacro4] = 3;
        macroCcIdToIdx[kMacro5] = 4;
        macroCcIdToIdx[kMacro6] = 5;
    }
    ~cInstrumentEditor() {}
    Synth* getSynth() { return synth; };

    void showDefaultScreen();
    void showActualInstrument();
    void showTitleBar();

    void refreshFramePosition();
    void activateLabelsBorder();

    void setBaseScreenFunct();
    void setDefaultScreenFunct();
    void clearDefaultScreenFunct();

    void lightUpPadBoard();

    void setDefaultValue(uint8_t place);

    void changeParamValue(int value, ValueChangeSource source = kArrowButton);

    void cancelPopups();
    void hideControlUnderMenu();

    //----------------------------------
    strLabelData labelArrow;
    strLabelData labelImage;
    strLabelData labelDataMore;

    hControl label[8];
    hControl doubleLabelAutomation;
    hControl barControl[8];
    hControl blankSpaceCover[2];
    hControl noteLabel;

    hControl list1Control;
    hControl list2Control;
    hControl list3Control;
    hControl list4Control;

    strList list1Data;
    strList list2Data;
    strList list3Data;
    strList list4Data;

    hControl modelListControl;
    strNewListData modelListData;

    hControl imgGridControl;
    strImgGridData imgGridData;

    hControl paramsListControl;
    strNewListData paramsListData;

    hControl bgLabel;
    hControl frameControl;
    strFrameData frameData;

    uint8_t selectedPlace[mtInstEditModeCount];
    uint32_t localActiveBarColors[5];
    uint32_t localInactiveBarColors[5];

    mtInstrumentEditorMode mode;

    strInstrument* editorInstrument;

    bool rollListOver;

    char labelText[8][12];

    //----------------------------------
    // MIDI CC processing
    void onControlChangeReceive(int param, int value);
    int16_t getControlChangeDelta(SampleInstrumentParamsCC param, int cc_value);
    void changeControlChangeParam(SampleInstrumentParamsCC param, int16_t delta);
    int getEnvelopeIdx(SampleInstrumentParamsCC param);

    //----------------------------------
    // multi value edit
    select_node_t selectNodes[MAX_SELECT_NODES];

    void addNode(editFunct_t funct, uint8_t nodeNum, uint8_t reverseInput = 0);
    void removeNode(uint8_t nodeNum);
    void stepThroughNodes(int16_t value, bool invert);
    void clearAllNodes();
    void cancelMultiFrame();
    bool isAnyNodeActive();

    //----------------------------------
    // instrument params
    hControl filterModeListControl;
    strList filterModeList;
    uint8_t filterModeListPos;

    void showInstrumentParams();

    void showParamsVolume();
    void showParamsPanning();
    void showParamsTune();
    void showParamsFineTune();
    void showFilterType();
    void showFilterCutOff();
    void showFilterResonance();
    void showParamsDelaySend();
    void showParamsReverbSend();
    void showParamsOverdrive();
    void showParamsBitDepth();

    static void changeParamsVolume(int16_t value);
    static void changeParamsPanning(int16_t value);
    static void changeParamsTune(int16_t value);
    static void changeParamsFineTune(int16_t value);
    static void changeFilterType(int16_t value);
    static void changeFilterCutoff(int16_t value);
    static void changeFilterResonance(int16_t value);
    static void changeParamsDelaySend(int16_t value);
    static void changeParamsReverbSend(int16_t value);
    static void changeParamsOverdrive(int16_t value);
    static void changeParamsBitDepth(int16_t value);

    void setDefaultVolume();
    void setDefaultPanning();
    void setDefaultTune();
    void setDefaultFinetune();
    void setDefaultFilterType();
    void setDefaultCutoff();
    void setDefaultResonance();
    void setDefaultDelaySend();
    void setDefaultReverbSend();
    void setDefaultOverdrive();
    void setDefaultBitDepth();

    //----------------------------------
    // envelopes lists
    uint8_t selectedEnvelope;

    void showInstrumentEnv();

    void showEnvList();
    void showEnvState();
    void showEnvAttack();
    void showEnvDecay();
    void showEnvSustain();
    void showEnvRelease();
    void showEnvAmount();
    void showLfoShape();
    void showLfoSpeed();
    void showLfoAmount();
    void showWtEnvWave();
    void showWtWarpXY();
    void showWtWarpX();
    void showWtWarpY();
    void showWtSustain();

    static void changeSelectedEnv(int16_t value);
    static void changeSelectedEnvState(int16_t value);
    static void changeSelectedEnvAttack(int16_t value);
    static void changeSelectedEnvDecay(int16_t value);
    static void changeSelectedEnvSustain(int16_t value);
    static void changeSelectedEnvRelease(int16_t value);
    static void changeSelectedEnvAmount(int16_t value);
    static void changeSelectedLfoShape(int16_t value);
    static void changeSelectedLfoSpeed(int16_t value);
    static void changeSelectedLfoAmount(int16_t value);
    static void changeSelectedWtWave(int16_t value);
    static void changeSelectedWtWarpXY(int16_t value);
    static void changeSelectedWtWarpX(int16_t value);
    static void changeSelectedWtWarpY(int16_t value);
    static void changeSelectedWtSustain(int16_t value);

    void changeEnvState(int idx, int16_t value);
    void changeEnvAttack(int idx, int16_t value);
    void changeEnvDecay(int idx, int16_t value);
    void changeEnvSustain(int idx, int16_t value);
    void changeEnvRelease(int idx, int16_t value);
    void changeEnvAmount(int idx, int16_t value);
    void changeLfoShape(int idx, int16_t value);
    void changeLfoSpeed(int idx, int16_t value);
    void changeLfoAmount(int idx, int16_t value);
    void changeWtWave(int idx, int16_t value);
    void changeWtWarpXY(int idx, int16_t value);
    void changeWtWarpX(int idx, int16_t value);
    void changeWtWarpY(int idx, int16_t value);
    void changeWtSustain(int idx, int16_t value);

    void setDefaultEnvAttack();
    void setDefaultEnvDecay();
    void setDefaultEnvSustain();
    void setDefaultEnvRelease();
    void setDefaultEnvAmount();
    void setDefaultLfoShape();
    void setDefaultLfoSpeed();
    void setDefaultLfoAmount();
    void setDefaultWtWave();
    void setDefaultWtWarp();
    void setDefaultWtSustain();

    //----------------------------------
    // instrument synthesizer
    hControl instrumentSynthCCListControl;
    hControl instrumentListControl;

    strList instSynthCCData;
    strList instData;

    strLabelData synthCCArrows;
    strLabelData instArrows;

    uint8_t instSynthCCListPos;
    uint8_t instListPos;

    void showSynthCCList();
    void showInstList();
    void changeSynthCCList(int16_t value);
    void changeInstList(int16_t value);

    void showInstrumentSynth();
    void setInstrumentSynthScreenFunct();

    //----------------------------------
    // sends screen
    void switchToEffectScreen();
    void setEffectScreenFunct();
    void showEffectScreen();
    void showSendScreenFrame();

    bool isEffectsWindow;
    uint8_t selectedPlaceSends;

    float calcInstrumentVolumeDecybelValue(uint8_t val);
    float calcInstrumentSendsDecybelValue(uint8_t val);

    //----------------------------------
    // instr MIDI
    hControl ccNameListControl[6];
    strList ccNameListData[6];

    uint8_t getActualMidiInstrumentCCValue(int ccIndex);

    void showInstrumentMidiParams();

    void showParamsVelocity();
    void showParamsOffset();
    void showParamsCC(uint8_t index);

    void setDefaultMidiVelocity();
    void setDefaultMidiOffset();
    void setDefaultMidiCC(uint8_t index);
    void setPlayButtonAction();
};

extern cInstrumentEditor instrumentEditor;

#endif /* INTERFACE_INSTRUMENTEDITOR_H_ */
