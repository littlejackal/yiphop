#ifndef INTERFACE_FILEBROWSER_GLOBALFILEBROWSER_H_
#define INTERFACE_FILEBROWSER_GLOBALFILEBROWSER_H_

#include <stddef.h>
#include "Callback.h"
#include "FileBrowser.h"
#include "core/modulesBase.h"
#include "mtKeyboardManager.h"

#include <inttypes.h>
#include <string>
#include <utility>
#include <vector>

struct GlobalFileBrowserConfig
{
    GlobalFileBrowserConfig()
      : mode(Mode::kLoadWav),
        title("Load File"),
        initialDirectory("/"),
        defaultFileName("sample"),
        extensionFilter(".wav"),
        returnModule(NULL),
        returnModuleOptions(0),
        contextKey(""),
        rememberLastPath(true),
        confirmOverwrite(true),
        allowDelete(true),
        packageMarkerFile("project.mt"),
        confirmButtonLabel(""),
        maxNameLength(30),
        secondaryListTitle(""),
        initialSecondaryIndex(0),
        initialSelectedName(""),
        notifyHighlightOnOpen(true)
    {
    }

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct Mode
    {
        enum type
        {
            kLoadWav,
            kSaveWav,
            kLoadGenericFile,
            kSaveGenericFile,
            kLoadFolderPackage,
            kSaveFolderPackage
        };

        Mode() : value_(0) {}
        Mode(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    Mode mode;
    std::string title;
    std::string initialDirectory;
    std::string defaultFileName;
    std::string extensionFilter;
    ModuleBase* returnModule;
    uint32_t returnModuleOptions;
    Callback<void(const std::string& fullPath)> onConfirm;
    Callback<void()> onCancel;

    std::string contextKey;
    bool rememberLastPath;
    bool confirmOverwrite;
    bool allowDelete;
    std::string packageMarkerFile;
    std::string confirmButtonLabel;
    uint8_t maxNameLength;

    Callback<void(const std::string& fullPath)> onPreviewStart;
    Callback<void()> onPreviewStop;
    Callback<void(const std::string& fullPath, bool isSelectable)> onHighlightChange;
    Callback<void(uint8_t pad, uint8_t state, int16_t velo)> onPadEvent;
    Callback<std::string(const std::string& fullPath, bool isFolder, bool isPackage)>
      onDescribeItem;
    Callback<std::string(const std::string& fullPath,
                              const char* rawName,
                              bool isFolder,
                              bool isPackage)>
      onFormatItemLabel;
    Callback<bool(const std::string& fullPath,
                       bool isFolder,
                       bool isPackage,
                       std::string& outDenyReason)>
      canDelete;
    Callback<bool(const std::string& fullPath, bool isFolder, bool isPackage)> onDelete;

    std::string secondaryListTitle;
    std::vector<std::string> secondaryListItems;
    int initialSecondaryIndex;
    Callback<void(int index, const std::string& item)> onSecondaryConfirm;

    std::string initialSelectedName;
    bool notifyHighlightOnOpen;
};

class cGlobalFileBrowser : public ModuleBase
{
  public:
    cGlobalFileBrowser()
        : fileBrowserData(),
          explorerList(),
          secondaryList(),
          frameData(),
          focusedPane(FocusPane::kExplorer),
          selectedPlace(0),
          dialogState(DialogState::kBrowse),
          keyboardPurpose(KeyboardPurpose::kNone),
          savedPrevModule(NULL),
          savedPrevModuleOptions(0),
          label(),
          bgLabel(-1),
          frameControl(-1),
          explorerLabelControl(-1),
          explorerListControl(-1),
          middleHeaderControl(-1),
          secondaryListControl(-1),
          inspectorLabel(),
          previewVolumeBarControl(-1),
          middleCoverControl(-1),
          rightCoverControl(-1),
          explorerPathText(),
          middleHeaderText(),
          customExtBuffer(),
          packageMarkerBuffer(),
          previewVolumeText(),
          inspectorText(),
          confirmInfoText(),
          deleteDeniedText(),
          pendingEnteredName(),
          secondaryListPos(0),
          explorerHeaderColors(),
          middleHeaderColors() {}
    virtual ~cGlobalFileBrowser() {}

    void initDisplayControls();
    void destroyDisplayControls() {}
    void start(uint32_t options);
    void stop();
    void update();

    void configure(const GlobalFileBrowserConfig& cfg);

    void showBrowserScreen();
    void refreshBrowserScreen();
    void showKeyboardScreen(const char* titleText, const char* confirmLabel);

    void setMainFunctions();

    void handleEncoderOrArrows(int16_t delta, bool isEncoder);
    void handleLeftRight(int dir);
    void handleEnterOrInsert();
    void handleActionButtonPress(uint8_t button);
    void handleActionButtonRelease(uint8_t button);
    void handleKeyboardButtonPress(uint8_t button);
    void handleDeleteRequest();
    void handlePadInput(uint8_t pad, uint8_t state, int16_t velo);

    void startFilePreview();
    void stopFilePreview();
    void updatePreviewVolumeText(bool showDb);

    void openNewFolderKeyboard();
    void openSaveFileKeyboard();
    void confirmKeyboard();
    void cancelKeyboard();

    void confirmLoadSelectedItem();
    void cancelBrowser();

    void confirmDialogAction();
    void cancelDialogAction();

    bool isSaveMode() const;
    bool isPackageMode() const;
    bool hasPreviewVolumePane() const;
    bool hasSecondaryListPane() const;
    bool isSelectableItemSelected() const;
    bool canEnterSelectedFolder() const;
    bool canShowDeleteForCurrentItem() const;
    bool isFileSelected() const;
    std::string getSelectedPathIfSelectable() const;

    GlobalFileBrowserConfig config;
    FileBrowser fileBrowser;
    FileBrowserData fileBrowserData;
    strList explorerList;
    strList secondaryList;
    strFrameData frameData;

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct FocusPane
    {
        enum type
        {
            kExplorer = 0,
            kSecondaryList = 1,
            kPreviewVolume = 2
        };

        FocusPane() : value_(0) {}
        FocusPane(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct DialogState
    {
        enum type
        {
            kBrowse = 0,
            kConfirmOverwrite,
            kConfirmDelete
        };

        DialogState() : value_(0) {}
        DialogState(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    FocusPane focusedPane;
    uint8_t selectedPlace;
    DialogState dialogState;

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct KeyboardPurpose
    {
        enum type
        {
            kNone = 0,
            kNewFolder,
            kSaveFile
        };

        KeyboardPurpose() : value_(0) {}
        KeyboardPurpose(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };
    KeyboardPurpose keyboardPurpose;
    ModuleBase* savedPrevModule;
    uint32_t savedPrevModuleOptions;

  private:
    void returnToCallerModule();
    void rebuildFocusLayout();
    void rebuildExplorerDisplayLabels();
    void updateInspectorLabels();
    void notifyHighlightChanged();
    void saveCurrentContext() const;
    std::string buildEffectiveContextKey() const;
    std::string getSelectedFullPath() const;
    std::string getPrimaryExtension() const;
    void showConfirmPopup(const char* line1, const char* line2, const char* confirmLabel);
    void executeCommitSave(const std::string& fullPath);

    hControl label[8];
    hControl bgLabel;
    hControl frameControl;
    hControl explorerLabelControl;
    hControl explorerListControl;
    hControl middleHeaderControl;
    hControl secondaryListControl;
    hControl inspectorLabel[4];
    hControl previewVolumeBarControl;
    hControl middleCoverControl;
    hControl rightCoverControl;

    char explorerPathText[kMaxFilePathLen + 4];
    char middleHeaderText[32];
    char customExtBuffer[48];
    char packageMarkerBuffer[32];
    char previewVolumeText[24];
    char inspectorText[4][64];
    char confirmInfoText[128];
    // The popup keeps the pointer it is given and draws from it later.
    char deleteDeniedText[64];
    char pendingEnteredName[64];
    std::string pendingSavePath;
    int secondaryListPos;
    uint32_t explorerHeaderColors[4];
    uint32_t middleHeaderColors[4];
};

extern cGlobalFileBrowser globalFileBrowser;

void openGlobalFileBrowser(const GlobalFileBrowserConfig& config);

namespace GlobalFileBrowser
{
inline void open(const GlobalFileBrowserConfig& config)
{
    openGlobalFileBrowser(config);
}

inline void loadWav(std::string title,
                    std::string initialDirectory,
                    ModuleBase* returnModule,
                    Callback<void(const std::string& fullPath)> onConfirm,
                    std::string contextKey = "",
                    uint32_t returnModuleOptions = 0)
{
    GlobalFileBrowserConfig cfg;
    cfg.mode = GlobalFileBrowserConfig::Mode::kLoadWav;
    cfg.title = title;
    cfg.initialDirectory = initialDirectory;
    cfg.extensionFilter = ".wav";
    cfg.returnModule = returnModule;
    cfg.returnModuleOptions = returnModuleOptions;
    cfg.onConfirm = onConfirm;
    cfg.contextKey = contextKey;
    openGlobalFileBrowser(cfg);
}

inline void saveWav(std::string title,
                    std::string initialDirectory,
                    std::string defaultFileName,
                    ModuleBase* returnModule,
                    Callback<void(const std::string& fullPath)> onConfirm,
                    std::string contextKey = "",
                    uint32_t returnModuleOptions = 0)
{
    GlobalFileBrowserConfig cfg;
    cfg.mode = GlobalFileBrowserConfig::Mode::kSaveWav;
    cfg.title = title;
    cfg.initialDirectory = initialDirectory;
    cfg.defaultFileName = defaultFileName;
    cfg.extensionFilter = ".wav";
    cfg.returnModule = returnModule;
    cfg.returnModuleOptions = returnModuleOptions;
    cfg.onConfirm = onConfirm;
    cfg.contextKey = contextKey;
    openGlobalFileBrowser(cfg);
}

inline void loadFile(std::string title,
                     std::string initialDirectory,
                     std::string extensionFilter,
                     ModuleBase* returnModule,
                     Callback<void(const std::string& fullPath)> onConfirm,
                     std::string contextKey = "",
                     uint32_t returnModuleOptions = 0)
{
    GlobalFileBrowserConfig cfg;
    cfg.mode = GlobalFileBrowserConfig::Mode::kLoadGenericFile;
    cfg.title = title;
    cfg.initialDirectory = initialDirectory;
    cfg.extensionFilter = extensionFilter;
    cfg.returnModule = returnModule;
    cfg.returnModuleOptions = returnModuleOptions;
    cfg.onConfirm = onConfirm;
    cfg.contextKey = contextKey;
    openGlobalFileBrowser(cfg);
}

inline void saveFile(std::string title,
                     std::string initialDirectory,
                     std::string defaultFileName,
                     std::string extensionFilter,
                     ModuleBase* returnModule,
                     Callback<void(const std::string& fullPath)> onConfirm,
                     std::string contextKey = "",
                     uint32_t returnModuleOptions = 0)
{
    GlobalFileBrowserConfig cfg;
    cfg.mode = GlobalFileBrowserConfig::Mode::kSaveGenericFile;
    cfg.title = title;
    cfg.initialDirectory = initialDirectory;
    cfg.defaultFileName = defaultFileName;
    cfg.extensionFilter = extensionFilter;
    cfg.returnModule = returnModule;
    cfg.returnModuleOptions = returnModuleOptions;
    cfg.onConfirm = onConfirm;
    cfg.contextKey = contextKey;
    openGlobalFileBrowser(cfg);
}

inline void loadPackageFolder(std::string title,
                              std::string initialDirectory,
                              std::string markerFile,
                              ModuleBase* returnModule,
                              Callback<void(const std::string& fullPath)> onConfirm,
                              std::string contextKey = "",
                              uint32_t returnModuleOptions = 0)
{
    GlobalFileBrowserConfig cfg;
    cfg.mode = GlobalFileBrowserConfig::Mode::kLoadFolderPackage;
    cfg.title = title;
    cfg.initialDirectory = initialDirectory;
    cfg.packageMarkerFile = markerFile;
    cfg.returnModule = returnModule;
    cfg.returnModuleOptions = returnModuleOptions;
    cfg.onConfirm = onConfirm;
    cfg.contextKey = contextKey;
    openGlobalFileBrowser(cfg);
}

inline void savePackageFolder(std::string title,
                              std::string initialDirectory,
                              std::string defaultName,
                              std::string markerFile,
                              ModuleBase* returnModule,
                              Callback<void(const std::string& fullPath)> onConfirm,
                              std::string contextKey = "",
                              uint32_t returnModuleOptions = 0)
{
    GlobalFileBrowserConfig cfg;
    cfg.mode = GlobalFileBrowserConfig::Mode::kSaveFolderPackage;
    cfg.title = title;
    cfg.initialDirectory = initialDirectory;
    cfg.defaultFileName = defaultName;
    cfg.packageMarkerFile = markerFile;
    cfg.returnModule = returnModule;
    cfg.returnModuleOptions = returnModuleOptions;
    cfg.onConfirm = onConfirm;
    cfg.contextKey = contextKey;
    openGlobalFileBrowser(cfg);
}
} // namespace GlobalFileBrowser

#endif /* INTERFACE_FILEBROWSER_GLOBALFILEBROWSER_H_ */
