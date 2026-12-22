#ifndef INTERFACE_PROJECTEDITOR_H_
#define INTERFACE_PROJECTEDITOR_H_

#include <string>
#include <inttypes.h>
#include <string.h>
#include "FileBrowser.h"
#include "core/modulesBase.h"
#include "mtKeyboardManager.h"

class FileBrowser;

class cProjectEditor : public ModuleBase
{
    // Callbacks for the global file browser (were lambdas).
    static bool browser_openBrowser_canDelete(const std::string& fullPath, bool, bool isPackage, std::string& outDenyReason);
    static bool browser_openBrowser_onDelete(const std::string& fullPath, bool, bool);
    static void browser_openBrowser_onSecondaryConfirm(int idx, const std::string&);
    static void browser_openBrowser_onConfirm(const std::string& fullPath);
    static void browser_openBrowser_onCancel();
    static void browser_openBrowser_onConfirm2(const std::string& fullPath);
    static void browser_openBrowser_onCancel2();
    static bool browser_openBrowser_onDelete2(const std::string& fullPath, bool isFolder, bool);
    static void browser_openBrowser_onConfirm3(const std::string& fullPath);
    static void browser_openBrowser_onCancel3();


  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}

    cProjectEditor()
        : pendingBrowserAction(PendingBrowserAction::kNone),
          pendingBrowserDir(),
          pendingBrowserName(),
          pendingRecentIdx(0),
          preserveAfterSaveOnStop(false),
          blankSpaceCover(-1),
          fileListControl(-1),
          recentListControl(-1),
          coverImg(-1),
          bgLabel(-1),
          browserLabelControl(-1),
          recentLabelControl(-1),
          selectedPlace(0),
          afterSaveOperation(noOperationAfterSave),
          stopAction(0),
          refreshCover(0),
          recentProjectListPos(0)
    {
        { static const hControl init_[8] = { -1 }; memcpy(label, init_, sizeof(label)); }
        currentBrowserMode = kNone;
        fileBrowserData.mode = kNotInitBrowser;
        fileBrowserData.browserList = NULL;
        fileBrowserData.selectionList = NULL;
    }
    virtual ~cProjectEditor() {}

    //-------------------------------------------------------------
    void showDefaultScreen();
    void setDefaultScreenFunct();

    //-------------------------------------------------------------
    void showExportWindow();
    void setExportWindowFuncts();
    void showLabelDuringExport();

    //-------------------------------------------------------------
    void showModBrowser(bool reloadList = true);
    void refreshModBrowser();
    void refreshModBrowserLabels();
    void setModBrowserFunct();

    //-------------------------------------------------------------
    void showProjectBrowser(bool reloadList = true);
    void refreshProjectBrowser();
    void refreshProjectBrowserLabels();
    void setProjectBrowserFunct();
    bool browserEnter();

    void showRecentList();
    void processRecentList();

    void cleanupListsData();

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct PendingBrowserAction
    {
        enum type
        {
            kNone = 0,
            kOpenProject,
            kOpenRecent,
            kImportMod
        };

        PendingBrowserAction() : value_(0) {}
        PendingBrowserAction(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };
    PendingBrowserAction pendingBrowserAction;
    char pendingBrowserDir[kMaxFilePathLen + 1];
    char pendingBrowserName[kMaxFileNameLen + 1];
    int pendingRecentIdx;
    bool preserveAfterSaveOnStop;

    void executePendingBrowserOpen();

    //-------------------------------------------------------------
    void showClockWarning();
    void setClockWarningScreenFunct();
    //-------------------------------------------------------------

    void lightUpPadBoard();

    void createNewProject();

    void saveProject();

    uint8_t loadProjectValues();

    // FileBrowserMode lastBrowserMode;

    enum BrowserMode
    {
        kNone,
        kOpenProject,
        kOpenMod,
        kSaveAsProject
    };

    BrowserMode currentBrowserMode;

    void openBrowser(BrowserMode mode);

    //-------------------------------------------------------------
    strLabelData labelArrow;
    strList projectList;
    strList recentList;
    strFrameData frameData;

    hControl frameControl;
    hControl label[8];
    hControl blankSpaceCover;
    hControl fileListControl;
    hControl recentListControl;
    hControl coverImg;
    hControl bgLabel;
    hControl browserLabelControl;
    hControl recentLabelControl;

    uint8_t selectedMod;
    char** modsList;
    uint8_t modsListLength;

    //-------------------------------------------------------------
    void functShowSaveLastWindow();
    void functShowSaveLastWindowBeforeOpen();
    void functShowSaveLastWindowBeforeExportToMod();
    void functShowOverwriteWindow();
    void showSaveLastWindow();

    void showDeleteProjectLastWindow(bool deletingProject);
    void showDeleteModLastWindow();

    void showKeyboard(const char* confirmButtonText);
    void showOverwriteWindow();

    void showStopPatternWindow();
    // yiphop: the load-time project check's question (LoadCheck.h).
    void showLoadCheckWindow();
    void setLoadCheckFunct();
    void setStopPatternFunct();

    void activateLabelsBorder();
    int selectedPlace;

    //-------------------------------------------------------------
    enum AfterSaveOperation
    {
        noOperationAfterSave = 0,
        newProjectAfterSave,
        openProjectAfterSave,
        openRecentAfterSave,
        importModAfterSave,
        exportModAfterSave
    };

    AfterSaveOperation afterSaveOperation;
    char* afterSavePath;
    char* afterSaveName;
    void cleanupAfterSaveData();

    //-------------------------------------------------------------

    char currentInfo[100];

    enum stopAction
    {
        stopActionOpenProject = 1,
        stopActionNewProject,
        stopActionExport,
        stopActionImportMod,
        stopActionExportIt
    };
    uint8_t stopAction;

    // project cover
    uint8_t refreshCover;
    elapsedMillis coverDelay;
    void hideProjectCover();
    void refreshProjectCover(uint16_t delay_ms);

    // export
    void startExport(uint8_t source);

    // clock for export setup
    bool checkClockConfig(uint8_t source);
    uint8_t saveClockConfig;
    uint8_t saveExportSource;

    FileBrowserData fileBrowserData;
    FileBrowser fileBrowser;

    char* recentProjectNameList[kRecentProjectListLength];
    int recentProjectListPos;
    void changeRecentListPos(int value);
};

extern cProjectEditor projectEditor;

#endif /* INTERFACE_PROJECTEDITOR_H_ */
