#ifndef INTERFACE_FILEMANAGER_FILEMANAGERMODULE_H_
#define INTERFACE_FILEMANAGER_FILEMANAGERMODULE_H_

#include <stddef.h>
#include <string.h>
#include "FileBrowser.h"
#include "FileOpsWorker.h"
#include "core/modulesBase.h"
#include "mtKeyboardManager.h"

#include <inttypes.h>

class cFileManagerModule : public ModuleBase
{
  public:
    cFileManagerModule()
        : activePane(0),
          modalState(ModalState::kBrowse),
          shiftHeld(false),
          previewHeld(false),
          applyCollisionToAll(false),
          savedActivePane(0),
          hasSavedPaths(false),
          scratchState(NULL),
          clipboardItems(NULL),
          clipboardCount(0),
          pendingBatchScratch(NULL),
          pendingOpType(FileOpsWorker::OpType::kNone),
          pendingOpItems(NULL),
          pendingOpCount(0),
          pendingOpHasDst(false),
          lastReportedProgress(-1),
          lastReportedCurIdx(-1),
          lastReportedTotal(-1),
          lastReportedScanning(false),
          bgLabel(-1),
          frameControl(-1),
          frameData()
    {
        // Arrays are zeroed here, not value-initialized in the list above:
        // for an array of a class type (strLabelData) MIPSpro calls
        // __vec_new_eh_zero, which its runtime lacks.
        memset(savedPanePos, 0, sizeof(savedPanePos));
        memset(label, 0, sizeof(label));
        for (int i = 0; i < 2; i++)
            transferArrowData[i] = strLabelData();
        memset(headerColorsActive, 0, sizeof(headerColorsActive));
        memset(headerColorsInactive, 0, sizeof(headerColorsInactive));
    }
    virtual ~cFileManagerModule() {}

    void initDisplayControls();
    void destroyDisplayControls() {}
    void start(uint32_t options);
    void stop();
    void update();

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct ModalState
    {
        enum type
        {
            kBrowse = 0,
            kConfirmDelete,
            kCollisionPrompt,
            kProgress,
            kKeyboardNewFolder,
            kKeyboardRename,
            kInfoPopup,
            kPreviewVolume
        };

        ModalState() : value_(0) {}
        ModalState(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    void setMainFunctions();

    void handleEncoderOrArrows(int16_t delta, bool isEncoder);
    void handleLeftRight(int dir);
    void handleEnter();
    void handleHome();
    void handleShiftState(uint8_t state);
    void handleCopyButton();
    void handleDeleteButton();
    void handleActionButtonPress(uint8_t button);
    void handleActionButtonRelease(uint8_t button);
    void handlePadInput(uint8_t pad, uint8_t state, int16_t velo);

    void startFilePreview();
    void stopFilePreview();

    ModalState getModalState() const { return modalState; }
    bool isKeyboardActive() const { return keyboardManager.getState() != 0; }

    // Active-only cold strings & worker live inside externalRamScratchBuff (0 B internal RAM)
    struct ActiveScratchState
    {
        ActiveScratchState() : renameOrigIsFolder(false) {}

        FileOpsWorker worker;
        char clipboardSrcDir[kMaxFilePathLen + 1];
        char renameOrigPath[kMaxFilePathLen + 1];
        char renameOrigName[kMaxFileNameLen + 1];
        bool renameOrigIsFolder;
        char pendingOpSrcDir[kMaxFilePathLen + 1];
        char pendingOpDstDir[kMaxFilePathLen + 1];
        char popupLine1[80];
        char popupLine2[80];
        char progressTitleText[48];
        char toastText[64];
        char titleRightText[32];
        char previewVolText[24];
    };

  private:
    struct PaneState
    {
        PaneState()
            : browserData(),
              listControlData(),
              headerControl(-1),
              listControl(-1),
              headerText(),
              selectionCount(0),
              shiftAnchor(-1) {}

        FileBrowser browser;
        FileBrowserData browserData;
        strList listControlData;
        hControl headerControl;
        hControl listControl;
        char headerText[48];
        int selectionCount;
        int shiftAnchor;
    };

    void setupPaneScratch(int paneIdx, uint8_t* browserBase);
    void refreshPane(int paneIdx, const char* selectName = NULL);
    void syncPaneListControl(int paneIdx);
    void updatePaneHeaderText(int paneIdx);
    void clearPaneSelection(int paneIdx);
    void toggleItemSelection(int paneIdx, int pos);
    void selectAllInPane(int paneIdx);
    void applyShiftRangeSelection(int paneIdx, int prevPos, int newPos);
    void recountPaneSelection(int paneIdx);
    void rewindPaneToTop(int paneIdx);

    bool isParentEntry(int paneIdx, int pos) const;
    bool isFolderAt(int paneIdx, int pos) const;
    bool isWavFileAt(int paneIdx, int pos) const;
    bool isViewableFileAt(int paneIdx, int pos) const;
    bool getItemFullPath(int paneIdx, int pos, char* outPath, int outSize) const;
    void openSelectedInViewer();
    void getActiveProjectPath(char* outPath, int outSize) const;

    int gatherTargetItems(int paneIdx, FileOpsWorker::BatchItem* outItems, int maxItems) const;

    void showBrowseScreen();
    void refreshBrowseUI();
    void refreshActionButtonLabels();
    void updateTitleBarStatus();

    void openNewFolderKeyboard();
    void openRenameKeyboard();
    void showKeyboardUI(const char* titleText, const char* confirmLabel);
    void confirmKeyboard();
    void cancelKeyboard();

    void triggerTransfer(FileOpsWorker::OpType op);
    void triggerPaste();
    void triggerDelete();
    void startWorkerBatch(FileOpsWorker::OpType op,
                          const char* srcDir,
                          const char* dstDir,
                          const FileOpsWorker::BatchItem* items,
                          int count);

    void showConfirmDeletePopup(const char* line1, const char* line2);
    void showCollisionPopup();
    void showInfoPopup();
    void showProgressUI();
    void formatProgressTitle();
    void dismissPopupToBrowse(bool refreshBothPanes);

    void handleConfirmDeleteButton(uint8_t button);
    void handleCollisionButton(uint8_t button);
    void handleProgressButton(uint8_t button);
    void handleKeyboardButton(uint8_t button);
    void handleInfoPopupButton(uint8_t button);

    void exitToProjectEditor();

    PaneState panes[2];
    int activePane;
    ModalState modalState;

    bool shiftHeld;
    bool previewHeld;
    bool applyCollisionToAll;

    // Remember pane cursor positions across visits (paths live in EXTERNAL_RAM)
    int savedPanePos[2];
    int savedActivePane;
    bool hasSavedPaths;

    ActiveScratchState* scratchState;

    // Clipboard & pending op pointers (item arrays live in externalRamScratchBuff)
    FileOpsWorker::BatchItem* clipboardItems;
    int clipboardCount;

    FileOpsWorker::BatchItem* pendingBatchScratch;
    FileOpsWorker::OpType pendingOpType;
    const FileOpsWorker::BatchItem* pendingOpItems;
    int pendingOpCount;
    bool pendingOpHasDst;

    int lastReportedProgress;
    int lastReportedCurIdx;
    int lastReportedTotal;
    bool lastReportedScanning;

    // UI Controls
    hControl label[8];
    strLabelData transferArrowData[2];
    hControl bgLabel;
    hControl frameControl;
    strFrameData frameData;

    uint32_t headerColorsActive[4];
    uint32_t headerColorsInactive[4];
};

extern cFileManagerModule fileManagerModule;

#endif /* INTERFACE_FILEMANAGER_FILEMANAGERMODULE_H_ */
