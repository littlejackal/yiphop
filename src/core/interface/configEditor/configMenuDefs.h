#ifndef INTERFACE_CONFIGEDITOR_CONFIGMENUDEFS_H_
#define INTERFACE_CONFIGEDITOR_CONFIGMENUDEFS_H_

#include "mtStructs.h"
#include "scales.h"
#include <inttypes.h>

typedef enum enMenuType
{
    menuTypeEmpty,
    menuTypeGroup,
    menuTypeItem

} menu_t;

typedef enum enMenuItemType
{
    menuItemTypeEmpty,
    menuItemTypeValueU8,
    menuTypeItemListValues,
    menuTypeItemListText,
    menuTypeItemListTextWithAction,
    menuTypeItemLabel,
    menuTypeItemLabelPtr,
    menuTypeItemActionButton

} menu_item_t;

struct strItemTypeValue8
{
    uint8_t* value;
    uint8_t min;
    uint8_t max;
    uint8_t interval; // narazie nie uzywane
    uint8_t dev;
};

struct strItemTypeListValues
{
    uint8_t* value;
    uint8_t min;
    uint8_t max;
    uint8_t interval; // narazie nie uzywane
    uint8_t dev;
};

struct strItemTypeListText
{
    uint8_t* value;
    uint8_t count;
    const char* const* ptrText;
};

struct strItemTypeListTextWithAction
{
    uint8_t* value;
    uint8_t count;
    const char* const* ptrText;
    void (*funct1)(void);
};

struct strItemTypeLabel
{
    const char* text;
};

struct strItemTypeLabelPtr
{
    const char** text;
};

struct strItemTypeActionButton
{
    void (*funct1)(void);
    void (*funct2)(void);
};

const char emptyName[5] = "";
const char* const ptrEmptyName = emptyName;

//===========================================================
//===========================================================
//===========================================================
// templates

const char* const onOffStateTexts[2] = {
    "Off",
    "On",
};

// general

const char* const brightness[3] = {
    "Low",
    "Medium",
    "High",
};

const char* const themeChoices[3] = {
    "Original",
    "Monochrome",
    "Anniversary",
};

const char* const ptrFont[1] = {
    "Original",
};


const char* const recOptionsTexts[4] = {
    "Only notes",
    "Microtiming",
    "Velocity",
    "Microtiming + Velocity",
};

const char* const recThresholdTexts[16] = {
    "0",
    "-4",
    "-8",
    "-12",
    "-16",
    "-20",
    "-24",
    "-28",
    "-32",
    "-36",
    "-40",
    "-44",
    "-48",
    "-52",
    "-56",
    "-60",
};

const char* const performanceSourceTexts[2] = {
    "Global",
    "Per Project",
};

const char* const padsLayoutTexts[12] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12",
};

const char* const limiterModeTexts[2] = {
    "Subtle",
    "Extreme",
};

const char* const sendsModeTexts[2] = { "Pre-fader", "Post-fader" };

const char* const maxTracksTexts[kMaxTracksModeCount] = { "4", "8", "12", "16" };

const char* const numberingModeTexts[3] = {
    "Decimal, Steps from 0",
    "Decimal, Steps from 1",
    "Hexadecimal",
};

const char* const padPreviewInPatternEditTexts[3] = {
    "Off",
    "Track",
    "Pattern",
};

const char* const patternArrangementTexts[3] = {
    "Vertical Revolver",
    "Vertical Original",
    "Horizontal",
};

const char* const patternInfoTexts[3] = {
    "Additional info",
    "Track names",
    "Off",
};

const char* const noteDisplayModeTexts[2] = {
    "Original",
    "Traditional",
};

const char* const fileManagerConfirmTexts[3] = {
    "Confirm all",
    "Confirm delete",
    "Never ask",
};

// metronome

const char* const metroTimeSig[12] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12",
};

//===========================================================
//===========================================================
//===========================================================
// midi

// Indexes match enClockIn, enClockOut/enNotesOut and enNotesIn/enCCIn/
// enProgramChangeIn in mtMidi.h.
const char* const clockIn[2] = {
    "Internal",
    "MIDI In",
};

const char* const midiOut[2] = {
    "Off",
    "MIDI Out",
};

const char* const midiIn[2] = {
    "Off",
    "MIDI In",
};

const char* const middleC[4] = {
    "C-3",
    "C-4",
    "C-5",
    "C-6",
};

const char* const notesChannel[17] = {
    "ALL", "CH1",  "CH2",  "CH3",  "CH4",  "CH5",  "CH6",  "CH7",  "CH8",
    "CH9", "CH10", "CH11", "CH12", "CH13", "CH14", "CH15", "CH16",
};

const char* const slaveClockComp[kExternalClockCompMaxVal + 1] = {
    "-6", "-5", "-4", "-3", "-2", "-1", "0", "1", "2", "3", "4", "5", "6",
};

//############################################################################################
//						OPISY PARAMETROW MENU CONFIG (SD keys -> /System/Text/config_hints.txt)
//############################################################################################

const char pattDivDesc[] = "pattDiv";
const char displBrightDesc[] = "displBright";
const char displThemeDesc[] = "displTheme";
const char displFontDesc[] = "displFont";
const char padsBrightDesc[] = "padsBright";
const char recNotesDesc[] = "recNotes";
const char recThresholdDesc[] = "recThreshold";
const char perfPresDesc[] = "perfPres";

const char scaleDesc[] = "scale";

const char rootNoteDesc[] = "rootNote";
const char padLayDesc[] = "padLay";
const char antialDesc[] = "antial";
const char limiterDesc[] = "limiter";
const char sendsDesc[] = "sends";
const char headroomDesc[] = "headroom";
const char snapToZeroDesc[] = "snapToZero";
const char maxTracksDesc[] = "maxTracks";
const char hexModeDesc[] = "hexMode";
const char patternArraDesc[] = "patternArra";
const char patternInfo[] = "patternInfo";
const char noteDisplayModeDesc[] = "noteDisplayMode";
const char confirmFileDeleteDesc[] = "confirmFileDelete";
const char audioLatencyDesc[] = "audioLatency";
const char volumeTargetDesc[] = "volumeTarget";
const char midiDeviceDesc[] = "midiDevice";
const char midiPortDesc[] = "midiPort";
const char padsPrevDesc[] = "padsPrev";
const char slaveClockCompDesc[] = "slaveClockComp";
const char supportedCcInDesc[] = "supportedCcIn";
const char programChangeInDesc[] = "programChangeIn";


#endif /* INTERFACE_CONFIGEDITOR_CONFIGMENUDEFS_H_ */
