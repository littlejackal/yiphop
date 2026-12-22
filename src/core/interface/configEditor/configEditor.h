#ifndef INTERFACE_CONFIGEDITOR_H_
#define INTERFACE_CONFIGEDITOR_H_

#include <inttypes.h>
#include <string.h>
#include "core/modulesBase.h"

#include "mtStructs.h"

#include "configEditor/configMenuDefs.h"
#include "mtGridEditor.h"

#undef MAX_SELECT_NODES
#define MAX_SELECT_NODES 7

//#define GRID_EDITOR_ENABLED

enum enScreenType
{
    screenTypeGridScreen,
    screenTypePadScreen
};

class cConfigEditor : public ModuleBase
{

  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}

    cConfigEditor()
        : configPopupActive(0),
          audioPerformanceLabelControl(-1),
          memoryUsageLabelControl(-1),
          gridNameLabel(-1),
          instrumentLabel(-1),
          gridPadsControl(-1),
          padList(-1),
          selectedPlace(0),
          selectedPlacePadScreen(0),
          submenuShown(0),
          inlineInfoShown(0),
          itemEditorShown(0),
          ptrTempValuesList(NULL),
          configListShown(0),
          selectedConfigListPosition(0),
          resetConfigPopupShown(0),
          exitOnButtonRelease(0)
    {
        { static const hControl init_[2] = { -1 }; memcpy(blankSpaceCover, init_, sizeof(blankSpaceCover)); }
        { static const hControl init_[2] = { -1, -1 }; memcpy(padBar, init_, sizeof(padBar)); }
        editorInstrument = NULL;
        frameControl = -1;
        popoutWindowLabel = -1;
    }
    virtual ~cConfigEditor() {}

    //-----------------------------------------

    void showDefaultConfigScreen();
    void showMasterScreen();

    // void turnOffPerformanceMode();

    // menu
    void createConfigMenu();
    void hideConfigMenu();

    void createMenuBaseList();
    void reloadSubmenu();
    void loadConfigTextList(strItemTypeListText* itemSetup);
    void loadConfigValuesList(strItemTypeListValues* itemSetup);

    bool menuGoOut();
    void menuGoIn();
    void changeMenuListPosition(uint8_t list, int16_t value, uint8_t source = 0);
    void chanegeItemValue(void* selectedMenuItem, int16_t value);

    void configListConfirm(uint8_t list_pos);

    void itemEditorOpen(menu_item_t type,
                        const char* title,
                        const char* description,
                        const void* setup);
    void itemEditorClose();
    void itemEditorApply();
    void itemEditorChangeValue(int16_t value);

    void refreshConfigMenu();
    void setLabelByMenuItemType(uint8_t label, menu_item_t type, uint8_t variant = 0);
    void getSelectedItemInfo(void (**actionFunct)(void), void** menu_item, uint8_t* item_level);

    void setGridScreenFunction();
    void setPadScreenFunction();
    void reloadPadScreenDisplayedValue(uint8_t value);

    void showGridScreen();
    void refreshGridScreen();
    void hideGridScreen();
    void showPadScreen();
    void hidePadScreen();

    void refreshPadValue(uint8_t value, enScreenType screen);
    void refreshPadScreenFrame();

    void refreshGridScreenFrame();

    //

    //-----------------------------------------

    void setConfigScreenFunct();

    void activateLabelsBorder();
    void refreshListsColors();

    //
    hControl popoutWindowLabel;

    uint8_t configPopupActive;

    void showConfigList4(uint8_t list_width, uint8_t start, uint8_t length, char** listText);
    void showConfigList4Val(uint8_t* value,
                            uint8_t min,
                            uint8_t max,
                            uint8_t interval,
                            uint8_t dev);
    void hideConfigList();

    void changeConfigListPosition(int16_t value);

    void showConfigItemLabel(const char* text);
    void hideConfigItemLabel();

    void showConfigItemDesctription(const char* text);
    void hideConfigItemDesctription();

    void reloadConfigLabels();

    void showSubmenu();
    void hideSubmenu();



    void hidePopout();

    void showResetConfigPopout();
    void resetTrackerConfig(bool yes);

    void resizeLabelConfigDefault();
    void resizeLabelConfigMaster();


    //----------------------------------

    strFrameData frameData;
    strLabelData labelArrow[2];

    hControl label[8];
    hControl blankSpaceCover[2];
    hControl audioPerformanceLabelControl;
    hControl memoryUsageLabelControl;

    hControl configBasemenuListControl;
    hControl configSubmenuListControl;
    hControl configListControl;
    hControl configLabel;
    hControl creditsTextBox;
    hControl descriptionTextBox;

    hControl gridNameLabel;
    hControl instrumentLabel;

    hControl bgLabel;
    hControl frameControl;
    hControl gridPadsControl;

    hControl padBar[2];
    hControl padList;

    uint8_t selectedPlace;
    uint8_t selectedPlacePadScreen;

    strInstrument* editorInstrument;

    strTextBoxData textBoxData;

    strPadNamesGridEditor padNamesStruct;

    strList padListData;

    int16_t padScreenDisplayedValue[3];
    char microtuneValue[6];
    char padScreenTitleLabelName[20];
    uint8_t selectedPlaceGridScreen;

    static const char* padListNames[2];

    elapsedMillis infoDataRefresh;
    char audioPerformanceText[30];
    char audioPerformanceText2[30];
    char heapUsageText[30];
    char stackUsageText[30];
    //----------------------------------
    // listy

    strList basemenuList;
    strParamValueList submenuList;

    strList configList;

    uint8_t submenuShown;
    uint8_t inlineInfoShown;
    uint8_t itemEditorShown;

    char** ptrTempValuesList;
    uint16_t lastTempListLength;

    uint8_t configListShown;
    uint8_t selectedConfigListPosition;

    uint8_t resetConfigPopupShown;

    uint8_t exitOnButtonRelease;

    void changeLabelText(uint8_t labelIdx, const char* text);

    //---------- credits ------------

    void showInlineInfoPanel();
    void hideInlineInfoPanel();

    ///-------------------------------

    void saveConfigToEeprom();

    void showDiagnosticInfo();
};

extern cConfigEditor configEditor;

//===========================================================================
//===========================================================================
//===========================================================================


#endif /* INTERFACE_CONFIGEDITOR_H_ */
