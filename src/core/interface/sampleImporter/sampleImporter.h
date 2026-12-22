#ifndef INTERFACE_SAMPLEIMPORTER_H_
#define INTERFACE_SAMPLEIMPORTER_H_

#include <vector>
#include <stddef.h>
#include <inttypes.h>
#include "FileBrowser.h"
#include "Optional.h"
#include "core/modulesBase.h"
#include "mtKeyboardManager.h"
#include "mtStructs.h"

//#define PREVIOUS_POSITION_LIFO	25
#define MAX_SELECT 48

enum
{
    listFiles,
    listInstruments
};

class Encoder;

class cSampleImporter : public ModuleBase
{

  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}

    cSampleImporter()
        : selectedPlace(0),
          selectedPlaceBeforePreviewVolume(0),
          blockReturningToPreviousPlace(false),
          wasPreviewVolumeHeld(false),
          browserInitialized(false),
          locationExplorerCount(0),
          explorerNames(NULL),
          fileSelectionTab(NULL),
          selectedFile(0),
          dirGeneration(0),
          memUsageCacheDirGen(0),
          memUsageCacheFileIdx(0xFFFF),
          memUsageCacheRawBytes(0),
          memUsageCacheIsStereo(false),
          selectedSlot(0),
          memoryUsageAddOnMemoryFull(100),
          fullMemoryFlag(0),
          loadProgress(0),
          copyingProgress(0),
          lastCopyStatusFlag(0),
          currentCopyStatusFlag(0),
          copyElement(0),
          sampleType(0),
          firstMemBarLoadFlag(0),
          lastLoadStatusFlag(0),
          currentLoadStatusFlag(0),
          selectionActive(),
          refreshSpectrum(0),
          refreshSpectrumProgress(0),
          refreshPoints(0),
          refreshProgressCalc(0),
          importWithDelay(0),
          importEndPoint(MAX_16BIT),
          importPreviewEndPoint(MAX_16BIT),
          importSampleSamplesCount(0),
          importMemoryFree(0),
          importIsLoFi(0),
          importForceStream(0),
          sampleLoadMode(enSampleLoadMode::kRam),
          playProgressValue(0),
          playProgressInSpectrum(0),
          delayRefreshGUI(false),
          playInProgressFlag(0),
          importApplyNormalButtonLastStyle(255),
          importApplyLoFiButtonLastStyle(255),
          importApplyStreamButtonLastStyle(255),
          folderIsChanged(1),
          addNextFlag(0),
          addNextOffset(0),
          firstLineDeleteUnusedPopupOptions("This action will delete all unused instruments."),
          firstLineDeleteInfoPopup(firstLineDeletePopupOptions[oneInstrumentInfoPupupFirstLineText]),
          firstLineReplaceInfoPopup(firstLineDeletePopupOptions[oneInstrumentInfoPupupFirstLineText]),
          replaceSource(0) {}
    virtual ~cSampleImporter() {}

    void showDefaultScreen();
    void showActualInstrument();
    void showFilesTree();
    void showInstrumentsList();
    void showPreviewVolume();
    void refreshInstrumentsList();
    void showMemoryUsage();
    void activateLabelsBorder();
    void resizeWaveforms();

    void showStopPatternPopup();
    void hideStopPatternPopup();
    void setStopPatternFunction();
    void clearStopPatternFunction();
    void hidePopupButtons();

    void setDeleteInstrumentHandlerFunctions();
    void setDeleteUnusedInstrumentsHandlerFunctions();
    void setReplaceInstrumentHandlerFunctions();
    void clearInfoPopupHandlerFunctions();

    void showInfoPopupDeleteInstrument();
    void showInfoPopupReplaceInstrument();
    void hideInfoPopup();

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct enStopPatternAction
    {
        enum type
        {
            previewSD,
            previewBank,
            instrCopy,
            instrAdd,
            instrAddNext,
            instrDelete
        };

        enStopPatternAction() : value_(0) {}
        enStopPatternAction(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        int value_;
    } stopPatternAction;

    strList explorerList;
    strList instrumentList;

    strFrameData frameData;

    strLabelData labelArrow[2];

    static strTrackerSpectrum spectrum[2];
    strTrackerPoints points;
    std::vector<int8_t*> lowerData;
    std::vector<int8_t*> upperData;

    hControl label[8];

    hControl explorerListControl;
    hControl instrumentListControl;

    hControl memoryBarControl;
    hControl previewVolumeBarControl;
    hControl frameControl;

    hControl bgLabel;

    hControl explorerLabelControl;
    hControl instrumentLabelControl;

    hControl instrumentLabel;

    hControl spectrumControl[2];
    hControl progressCursor;
    hControl pointsControl;

    uint8_t selectedPlace;
    uint8_t selectedPlaceBeforePreviewVolume;
    bool blockReturningToPreviousPlace;
    bool wasPreviewVolumeHeld;

    void setDefaultScreenFunct();

    uint8_t changeFileSelection(int16_t value);
    uint8_t changeInstrumentSelection(int16_t value);
    void changePreviewVolume(int16_t value);
    void setDefaultPreviewVolume();

    // void setInstrumentsListPos(uint8_t pos);

    void showAddOrEnter(bool isShiftPressed);
    void showRename();

    void addNextColorControl();

    // copy paste
    void copyInstruments();
    void pasteInstruments();

    uint8_t instrCopyStart;

    uint8_t commonPreviewButton; // = interfaceButton2; // ustawiane w setDefaultScreenFunct()

    //--------------------------------------------------------------
    void refreshActionButtons();

    void BrowseOrAdd();
    void importSamples();

    // pliki wybranym folderze
    static const uint16_t kMaxExplorerEntries = 8192;
    FileBrowser fileBrowser;
    static FileBrowserData& browserData();
    bool browserInitialized;
    uint16_t locationExplorerCount;
    char** explorerNames;
    uint8_t* fileSelectionTab;
    uint16_t selectedFile;
    uint16_t dirGeneration;
    uint16_t memUsageCacheDirGen;
    uint16_t memUsageCacheFileIdx;
    uint32_t memUsageCacheRawBytes;
    bool memUsageCacheIsStereo;
    // Null for a row the list does not have: the list is empty, or it is being read again.
    const char* explorerRowName(uint16_t row) const;
    bool isFolderRow(uint16_t row) const;
    bool isFileRow(uint16_t row) const;
    void bindExplorerScratch();
    void refreshExplorerList(bool preserveCursor);
    bool buildEntryPath(uint16_t row, char* out, size_t outSize) const;
    uint32_t getEntryMemoryUsage(uint16_t row, bool* outIsStereo = NULL);
    char copyingInfo[20];

    //--------------------------------------------------------------

    // instrumenty
    void listInstrumentSlots();
    Optional<uint8_t> getFirstEmptyInstrumentSlot();
    uint8_t selectedSlot;

    uint8_t instrUseMap[kSampleInstrumentsCount + 1];
    bool stepDelete;
    void initDeleteUnusedInstruments();
    bool stepDeleteUnusedInstruments();

    //--------------------------------------------------------------
    // memory

    void calculateLoadProgress();
    void calculateCopyingProgress();
    uint8_t memoryUsage;
    strBarData memoryUsageAdd;
    const strBarData memoryUsageAddOnMemoryFull;
    int32_t currentSelectMemorySize;
    uint8_t fullMemoryFlag;
    uint8_t loadProgress;
    uint8_t copyingProgress;
    uint8_t lastCopyStatusFlag;
    uint8_t currentCopyStatusFlag;
    uint8_t copyElement;
    uint8_t sampleType;
    uint8_t copyElementsCount;
    uint8_t firstMemBarLoadFlag;

    uint8_t lastLoadStatusFlag;
    uint8_t currentLoadStatusFlag;

    //--------------------------------------------------------------
    // odsluch
    void playSelectedSdFile(uint16_t from, uint16_t to);
    void playSampleFromBank(uint8_t pad, uint8_t state, int16_t velo);
    void stopPlaying(uint8_t pad, uint8_t state, int16_t velo);
    void stopPlayingAll();
    void playFromPads(uint8_t pad, uint8_t state, int16_t velo);

    uint8_t playMode;

    enum
    {
        playModeStop,
        playModeSdFile,
        playModeSampleBank

    };

    //----------------------------------
    void showFileList();
    void rewindListToBeggining();
    void moveInstrListToEnd();

    uint8_t selectionActive[2];
    uint32_t explorerHeaderColors[4];
    uint32_t instrumentHeaderColors[4];
    uint8_t shiftPressed;
    static uint8_t instrumentSelectionTab[kSampleInstrumentsCount];
    uint8_t selectionLength[2];
    uint8_t* getSelectionTab(uint8_t whichSelect);
    uint16_t getSelectionLimit(uint8_t whichSelect) const;

    //----------------------------------
    // impport
    uint8_t refreshSpectrum;
    uint8_t refreshSpectrumProgress;
    uint8_t refreshPoints;
    uint8_t refreshProgressCalc;
    bool importWithDelay;

    uint16_t importStartPoint;
    uint16_t importEndPoint;

    uint16_t importPreviewStartPoint;
    uint16_t importPreviewEndPoint;

    uint32_t importSampleSamplesCount;
    uint32_t importMemoryFree;
    uint8_t importIsLoFi;
    uint8_t importForceStream;

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct enSampleLoadMode
    {
        enum type
        {
            kRam = 0,
            kAuto = 1,
            kStream = 2
        };

        enSampleLoadMode() : value_(0) {}
        enSampleLoadMode(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };
    enSampleLoadMode sampleLoadMode;

    void updateMemoryButtonLabel();
    void handleMemoryModeOrToggle();
    bool calcImportIsEnoughMemoryStream();

    uint16_t playProgressValue;
    uint16_t playProgressInSpectrum; // 0 - 600

    elapsedMillis playProgresValueTim;
    elapsedMillis refreshPlayProgressValue;

    void refreshGuiAfterDelay();
    elapsedMillis guiRefreshDelay;
    bool delayRefreshGUI;

    uint8_t playInProgressFlag;
    uint8_t importApplyNormalButtonLastStyle;
    uint8_t importApplyLoFiButtonLastStyle;
    uint8_t importApplyStreamButtonLastStyle;

    strZoomParams zoom;
    strSpectrumParams params;

    uint8_t selectedImportPlace;

    char startPointValueText[12];
    char endPointValueText[12];
    char playTimeValueText[12];
    char previewVolumeText[12];

    void calcPlayProgressValue();
    void startPreviewRefresh();
    void stopPreviewRefresh();

    void processPoints();

    void showImportScreen();
    void hideImportScreen();

    void setImportFuncts();

    void showImportStartPointValue();
    void showImportEndPointValue();
    void showImportPreviewValue();
    void hideImportPreview();
    void showImportApplyButtonStyle();

    void modImportStartPoint(int16_t value);
    void modImportEndPoint(int16_t value);

    void importPartOfSample();
    void importPartOfSampleWithDelay();
    void calcImportFreeMem();
    bool calcImportIsEnoughMemoryNormal();
    bool calcImportIsEnoughMemoryLoFi();

    //----------------------------------
    void updateSelection();

    uint16_t handleSelecting(uint16_t selectStart,
                             uint16_t selectMax,
                             int16_t value,
                             uint8_t fileCheck);

    void cancelSelect(uint8_t placeToCancel);
    int16_t getSelectionStart(uint8_t whichSelect);
    int16_t getSelectionEnd(uint8_t whichSelect);

    bool checkIfValidSelection(uint16_t positionToCheck);

    void handleMemoryBar();
    void calculateFileMemUsage();
    uint32_t estimateFileRamUsage(uint32_t rawBytes, bool isStereo);
    void calculateMemUsage();
    char memoryUsageValue[8];

    void setSelect();
    void frameSelectMode(uint8_t place, uint8_t mode);

    void displayDelete(uint8_t onOff);

    char instrToCreate[15];
    char* parseNewName(uint8_t num);
    uint8_t willCopyInstrFit(uint8_t length);
    uint8_t getActiveInstrInSelection();
    void resetInstrSel();

    void handleSequenceCopyingLoading();

    void showRenameKeyboard();

    uint8_t folderIsChanged;

    void previewColorControl();
    void renameColorControl();
    void deleteColorControl();
    void importColorControl();
    void deleteUnusedColorControl();
    bool checkIfAnyInstrActive();

    uint8_t addNextFlag;
    uint8_t addNextOffset;

    enum infoPupupFirstLineText
    {
        oneInstrumentInfoPupupFirstLineText,
        moreThanOneInstrumentInfoPupupFirstLineText,
        infoPupupFirstLineTextCount
    };

    static const char* firstLineDeletePopupOptions[infoPupupFirstLineTextCount];

    static const char* firstLineReplacePopupOptions[infoPupupFirstLineTextCount];

    const char* firstLineDeleteUnusedPopupOptions;

    const char* firstLineDeleteInfoPopup;
    const char* firstLineReplaceInfoPopup;

    uint8_t replaceSource;

    bool addNextOperationWantReplaceInstrument;
};

extern cSampleImporter sampleImporter;

#endif /* INTERFACE_SAMPLEIMPORTER_H_ */
