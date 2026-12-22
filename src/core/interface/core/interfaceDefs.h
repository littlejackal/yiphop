
#ifndef MT_INTERFACE_DEFS_H
#define MT_INTERFACE_DEFS_H

#include <stddef.h>
#include <inttypes.h>
#include "config.h"
#include "displayControls.h"
#include "mtSequencer.h"
#include "mtStructs.h"


//#define MT_INTERFACE_STARTUP_TIME 10000

//-------------------------------------------------------------
enum mtInterfacePadsDef
{
    // 1
    interfacePad0,
    interfacePad1,
    interfacePad2,
    interfacePad3,
    interfacePad4,
    interfacePad5,
    interfacePad6,
    interfacePad7,
    // 2
    interfacePad8,
    interfacePad9,
    interfacePad10,
    interfacePad11,
    interfacePad12,
    interfacePad13,
    interfacePad14,
    interfacePad15,
    // 3
    interfacePad16,
    interfacePad17,
    interfacePad18,
    interfacePad19,
    interfacePad20,
    interfacePad21,
    interfacePad22,
    interfacePad23,
    // 4
    interfacePad24,
    interfacePad25,
    interfacePad26,
    interfacePad27,
    interfacePad28,
    interfacePad29,
    interfacePad30,
    interfacePad31,
    // 5
    interfacePadKey0,

    interfacePadsCount = 48
};

enum mtInterfaceButtonsDef
{
    interfaceButton0,
    interfaceButton1,
    interfaceButton2,
    interfaceButton3,
    interfaceButton4,
    interfaceButton5,
    interfaceButton6,
    interfaceButton7,

    interfaceButton8,
    interfaceButton9,
    interfaceButton10,
    interfaceButton11,
    interfaceButton12,

    interfaceButton13,
    interfaceButton14,
    interfaceButton15,
    interfaceButton16,
    interfaceButton17,

    interfaceButton18,
    interfaceButton19,
    interfaceButton20,
    interfaceButton21,
    interfaceButton22,

    interfaceButton23,
    interfaceButton24,
    interfaceButton25,
    interfaceButton26,
    interfaceButton27,

    interfaceButton28,
    interfaceButton29,
    interfaceButton30,
    interfaceButton31,
    interfaceButton32,

    // TRACKER MINI
    interfaceButton33, // srokdowy
    interfaceButton34, // menu
    interfaceButton35, // fn1
    interfaceButton36, // fn2
    interfaceButton37, // fn3
    interfaceButton38, // fn4
    interfaceButton39, // +10
    interfaceButton40, // +1
    interfaceButton41, // -1
    interfaceButton42, // -10

    interfaceButton43, // game

    interfaceButtonsCount
};

enum mtInterfacePotsDef
{
    interfacePot0,

    interfacePotsCount
};

enum mtInterfaceButtonsFunctions
{
    //  stary układ
    //	interfaceButtonPlay 		= interfaceButton23,
    //	interfaceButtonRec 			= interfaceButton24,
    //	interfaceButtonCopy 		= interfaceButton25,
    //	interfaceButtonUp			= interfaceButton26,
    //	interfaceButtonPaste 		= interfaceButton27,
    //
    //	interfaceButtonShift 		= interfaceButton28,
    //	interfaceButtonEnter 		= interfaceButton29,
    //	interfaceButtonLeft 		= interfaceButton30,
    //	interfaceButtonDown 		= interfaceButton31,
    //	interfaceButtonRight 		= interfaceButton32,

    interfaceButtonPlay = interfaceButton23,
    interfaceButtonCopy = interfaceButton24,
    interfaceButtonInsert = interfaceButton25,
    interfaceButtonUp = interfaceButton26,
    interfaceButtonDelete = interfaceButton27,

    interfaceButtonRec = interfaceButton28,
    interfaceButtonShift = interfaceButton29,
    interfaceButtonLeft = interfaceButton30,
    interfaceButtonDown = interfaceButton31,
    interfaceButtonRight = interfaceButton32,

    interfaceButtonParams = interfaceButton8,
    interfaceButtonPerformance = interfaceButton9,
    interfaceButtonFile = interfaceButton10,
    interfaceButtonConfig = interfaceButton11,
    interfaceButtonMaster = interfaceButton12,
    interfaceButtonSampleLoad = interfaceButton13,
    interfaceButtonSamplePlay = interfaceButton14,
    interfaceButtonSampleEdit = interfaceButton15,
    interfaceButtonSampleRec = interfaceButton16,
    interfaceButtonSong = interfaceButton17,
    interfaceButtonNote = interfaceButton18,
    interfaceButtonInstr = interfaceButton19,
    interfaceButtonVol = interfaceButton20, // <<
    interfaceButtonFx = interfaceButton21,  // <<
    interfaceButtonPattern = interfaceButton22,

    interfaceButtonGame = interfaceButton43,

    interfaceButtonFx1 = interfaceButton21,
    interfaceButtonFx2 = interfaceButton20,

    interfaceButtonMiniMiddle = interfaceButton33,  // srokdowy
    interfaceButtonMiniMenu = interfaceButton34,    // menu
    interfaceButtonMiniFn1 = interfaceButton35,     // fn1
    interfaceButtonMiniFn2 = interfaceButton36,     // fn2
    interfaceButtonMiniFn3 = interfaceButton37,     // fn3
    interfaceButtonMiniFn4 = interfaceButton38,     // fn4
    interfaceButtonMiniPlus10 = interfaceButton39,  // +10
    interfaceButtonMiniPlus1 = interfaceButton40,   // +1
    interfaceButtonMiniMinus1 = interfaceButton41,  // -1
    interfaceButtonMiniMinus10 = interfaceButton42 // -10

};

//-------------------------------------------------------------
enum buttonStates
{
    buttonRelease = 0,
    buttonPress,
    buttonHold,
    buttonDouble
};

enum padStates
{
    padRelease,
    padPress,
    padChange
};

//-------------------------------------------------------------
enum interfacePopups
{
    mtNotePopup,
    mtIntrPopup,
    mtVolPopup,
    mtFxPopup,
    mtGlobalPopup

};

enum DisplayThemes
{
    kOriginal = 0,
    kMonochrome,
    kAnniversary,

    kCount
};

const char fileManagerPopupText[][30] = {
    "",
    "Loading files list",
    "Loading projects list",
    "", // unused
    "Importing sample to Project",
    "Copying sample",
    "Deleting Instruments",
    "Sample playback",
    "Loading project",
    "Loading project",
    "Saving project",
    "Saving project",
    "Loading pattern",
    "Exporting Song",
    "Exporting Song Stems",
    "Exporting Pattern",
    "Exporting Pattern Stems",
    "Exporting Selection",
    "Saving Recording",
    "Importing Recording",
    "Saving Sample",

    "Importing mod file",
    "Exporting to .it file",

    "Loading Samples",

    "Exporting Samples",
};
//-------------------------------------------------------------

enum interfaceEvents
{
    eventNone,
    eventLoadLastProjFailed,
    eventEventPadPress,
    eventLoadSampleBank,

    eventSwitchModule,
    eventSwitchToPreviousModule,
    eventSwitchModuleWithOptions,
    eventToggleActiveModule,

    eventActivateInfoViewer,
    eventActivateGameModule,



    interfaceEventsCount
};

enum enumMtOperatingMode
{
    mtOperatingModeNone,
    mtOperatingModeStartup,
    mtOperatingModeOpenProject,
    mtOperatingModeShowStartScreen,
    mtOperatingModeRun


};

struct strSpectrumParams
{
    strSpectrumParams() : address(NULL), length(0), recordInProgressFlag(0) {}

    int16_t* address;
    uint32_t length;
    uint8_t recordInProgressFlag;
};

struct strZoomParams
{
    strZoomParams()
      : zoomPosition(0),
        zoomWidth(MAX_16BIT),
        zoomStart(0),
        zoomEnd(MAX_16BIT),
        zoomValue(1),
        lastChangedPoint(0)
    {
    }

    uint16_t zoomPosition;
    uint16_t zoomWidth;
    int32_t zoomStart;
    int32_t zoomEnd;
    float zoomValue;
    int32_t zoomResolution;
    uint8_t lastChangedPoint;
};

class InterfaceGlobals
{
  public:
    InterfaceGlobals()
      : currentFirmwareBuild(NULL),
        refreshFileExplorer(false),
        devMode(false)
    {
    }
  private:
  public:
    char* padNamesPointer[48];

    char intrumentsNames[kTotalInstrumentsCount][SAMPLE_NAME_SIZE + 6];
    char* ptrIntrumentsNames[kTotalInstrumentsCount];

    //-----------------------------------------------------
    char currentFirmwareVersion[32];
    const char* currentFirmwareBuild;

    //-----------------------------------------------------
    static const bool invertValForList = false;

    uint8_t fxIdToName(uint8_t id)
    {
        //		uint8_t count;
        for (uint8_t count = 0; count < FX_COUNT; count++)
        {
            if (fxIDs[count] == id)
                return count;
        }

        return 0;
    }
    int16_t fxNameToId(int16_t name)
    {
        if (name >= FX_COUNT)
        {
            return 0;
        }
        else if (name >= 0)
            return fxIDs[name];
        else
            return name;
    }
    uint8_t fxNameCount()
    {
        for (uint8_t count = 1; count < FX_COUNT; count++)
        {
            if (fxIDs[count] == 0)
                return count;
        }

        return 0;
    }

    static const uint8_t fxIDs[FX_COUNT];

    static const char rndFxName[FX_NAME_SIZE + 4];

    static const char fxNames[FX_COUNT][FX_NAME_SIZE + 4];

    static const char fxShortNames[FX_COUNT][FX_NAME_SIZE + 4];

    static const char* const ptrAllFxNames[FX_COUNT + 1];

    static const char* const ptrAllFxNamesShort[FX_COUNT + 1];

    static const char* const* const ptrFxNames;

    char* fxDescPtr(int16_t id);

    // oswiezanie listy plikow w sampleloaderze
    bool refreshFileExplorer;
    bool devMode;
};

typedef void (*editFunct_t)(int16_t);
typedef uint8_t (*editFunct1_t)(int16_t);

typedef struct node
{
    uint8_t isActive;
    editFunct_t editFunct;
    uint8_t reverseInput;

} select_node_t;

typedef struct node1
{
    uint8_t isActive;
    editFunct1_t editFunct;
    uint8_t reverseInput;

} select_node1_t;

extern InterfaceGlobals interfaceGlobals;

#endif
