
#ifndef INTERFACE_INTERFACE_H_
#define INTERFACE_INTERFACE_H_

#include <stddef.h>
#include "core/interfaceDefs.h"
#include "core/modulesBase.h"
#include "elapsedMillis.h"
#include <inttypes.h>

#include "mtHardware.h"

#include "core/interfacePopups.h"
#include "interfaceMenuPopup.h"

typedef ModuleBase* hModule;
class InterfacePopups;
class InterfaceMenuPopup;
class Synth;

// Higher number = higher priority
enum action_priorities
{
    noSdCardPriority = 0x01U
};

// enumenActualBlockingScreen
//{
//	noneBlockingScreen = 0,
//	noSdScreen,
//};
class Platform;

class Interface
{
  public:
    Interface()
        : operatingMode(0),
          onScreenModule(NULL),
          lastOptions(0),
          toggledState(0),
          previousModule(NULL),
          previousModuleOptions(0),
          moduleBeforeToggle(NULL),
          moduleBeforeToggleOptions(0),
          specialScreenMode(specialScreenModeDisabled),
          minStartTimeCounter(0),
          startProjectLoadingProgress(0),
          startScreenControl(-1),
          projectLoadText("Opening last project..."),
          noSdTextControl(-1),
          descriptionTextBox(-1),
          fileManagerPopupEnabled(0),
          fileManagerPopupState(0),
          noProgressChangeCounter(0) {}
    ~Interface() {}

    // interface.cpp -----------------------------
    Platform* getPlatform();
    void begin(Platform* platform, Synth* synth);
    void update();
    void setOperatingMode(uint8_t mode);

    void activateModule(hModule module, uint32_t options);
    void deactivateModule(hModule module);
    hModule getPreviousModule() const;
    uint32_t getPreviousModuleOptions() const;
    void setPreviousModule(hModule module, uint32_t options);
    void switchModuleByButton(hModule module, uint8_t button, uint32_t options);
    void switchModuleToPrevious(hModule module, uint8_t options);
    int8_t getButtonIndex(uint8_t button);
    void toggleActiveModule(uint8_t state);
    bool isSongScreenActive();
    bool isPatternScreenActive();
    bool isPerformanceModeScreenActive();
    bool isMasterScreenActive();
    bool isInstrumentParamsScreenActive();
    bool isSamplePlayerScreenActive();

    void handleCardSlotAction(bool state);

    void refreshInterfaceControlsColors();

    friend void interfaceEnvents(uint8_t event, void* param1, void* param2, void* param3);

    // interfaceMisc.cpp -----------------------------
    void openStartupProject();
    uint8_t detectProjectLoadState();
    void openNewProject();

    void initStartScreen();
    void refreshStartScreen();
    void hideStartScreen();
    void destroyStartScreen();

    void activateInterface();
    void activateNoSdScreen();

    void showDisplayNoSdCard();
    void hideDisplayNoSdCard();



    void commonThingsUpdate();
    void processFileManagerPopupProgress(uint8_t status);

    // interfaceInputs.cpp -----------------------------
    void potChange(uint8_t n, int16_t value);
    void buttonChange(uint8_t n, uint8_t value);
    void padPressed(uint8_t n, int8_t x, int8_t y, uint8_t velo);
    void padReleased(uint8_t n);
    void padHold(uint8_t n);
    void SDCardChange(uint8_t state);
    void initSpecialMiniTrackerButtons();


    void changeMasterVolume(int value);

    Theme* theme();

    InputProcessor* ip;

  private:
    friend class InterfacePopups;
    friend class InterfaceMenuPopup;

    enum SpecialScreensMode
    {
        specialScreenModeDisabled = 0,
        noSdCardScreenMode
    };

    void processOperatingMode();
    void doStartTasks();
    void processStartScreen();
    bool isOnScreenModule(ModuleBase* module);

    static const uint8_t modulesCount;
    static const hModule modules[];

    static const uint8_t modulesButtonsCount;
    static const uint32_t modulesButtons[][3];

    uint8_t operatingMode;

    hModule onScreenModule;
    uint32_t lastOptions;

    uint8_t toggledState; // blokuje toggl(1) kiedy nie bylo toggle(0) a modul tez nie jest aktywny

    hModule previousModule;
    uint32_t previousModuleOptions;

    hModule moduleBeforeToggle;
    uint32_t moduleBeforeToggleOptions;

    SpecialScreensMode specialScreenMode;

    // interfaceMisc.cpp -----------------------------
    uint8_t minStartTimeCounter;
    uint8_t startProjectLoadingProgress;
    hControl startScreenControl;
    const char* projectLoadText;


    hControl noSdTextControl;
    hControl descriptionTextBox;

    // styl popupu interfejsu
    strPopupStyleConfig popupConfig;


    // globalne popupy fileManagera
    uint8_t fileManagerPopupEnabled;
    uint8_t fileManagerPopupState;
    int8_t fileManagerLastProgress;
    uint8_t noProgressChangeCounter;
    Platform* platform;
    FileSystem* fileSystem;

    Buttons buttons;

    Synth* synth;
};

extern Interface mtInterface;

extern void interfaceEnvents(uint8_t event, void* param1, void* param2, void* param3);

#endif /* INTERFACE_INTERFACE_H_ */
