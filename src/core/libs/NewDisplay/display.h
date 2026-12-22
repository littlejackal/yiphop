#ifndef LIBS_NEWDISPLAY_DISPLAY_H_
#define LIBS_NEWDISPLAY_DISPLAY_H_

#include <stddef.h>
#include <inttypes.h>
#include <typeinfo>

#include "CompressionRLE.h"
#include "displayControls.h"

#include "barControl.h"
#include "boxMenuControl.h"
#include "commonControls.h"
#include "gridEditorControl.h"
#include "horizontalBarControl.h"
#include "horizotnalTrackerControl.h"
#include "imgControl.h"
#include "imgGridControl.h"
#include "keyboardControl.h"
#include "lineIndicatorControl.h"
#include "list.h"
#include "multiLabelControl.h"
#include "newListControl.h"
#include "notePopoutControl.h"
#include "notesKeyboard.h"
#include "paramValueList.h"
#include "pointsControl.h"
#include "progressCursorControl.h"
#include "simpleBox.h"
#include "simpleTextControl.h"
#include "sliceControl.h"
#include "songPlayerControl.h"
#include "spectrumControl.h"
#include "startScreenControl.h"
#include "textBoxControl.h"
#include "textPopupControl.h"
#include "trackerControl.h"
#include "wtProgress.h"

#include "Themes.h"
#include "displayStructs.h"

#include "DisplayDriver.h"

// #########################################################################
//							KLASY
// #########################################################################

struct CompressedFontData
{
    const CompressedData* data;
    int count;
};

class FileSystem;

class cDisplay
{
    friend class cDebugLog;

  public:
    cDisplay();
    void begin(DisplayDriver* displayDriver, Timer* timer);
    void update();

    template<typename controlClass>
    hControl createControl(strControlProperties* properties)
    {
        cDisplayControl** newControlSlot = &controlsTable[0];

        uint8_t limit = 0;

        while (NULL != *newControlSlot)
        {
            newControlSlot++;
            if (++limit >= controlsCount)
                return -1;
        }

        if (((properties->style >> 8) & 15) > displayFontCount)
        {
            properties->style &= ~(15 << 8);
        }

        *newControlSlot = new controlClass(properties);
        (*newControlSlot)->fragment = takeFragment();

        return limit;
    }

    void destroyControl(hControl handle);
    void refreshControl(hControl handle);
    void synchronizeRefresh();
    void resetControlQueue();
    uint8_t isIdle();
    void forceAppedStage();
    void processDisplayUpdateImmediate();
    bool isControlsRefreshProcessIdle();

    void setControlPosition(hControl handle, int16_t x, int16_t y);
    void setControlSize(hControl handle, int16_t w, int16_t h);
    void setControlStyle(hControl handle, uint32_t style);
    void setControlStyle2(hControl handle, uint32_t style);
    void setControlShow(hControl handle);
    void setControlHide(hControl handle);
    void setAddControlStyle(hControl handle, uint32_t style);
    void setRemoveControlStyle(hControl handle, uint32_t style);
    void setControlText(hControl handle, const char* text);
    void setControlText2(hControl handle, const char* text);

    void setControlValue(hControl handle, int value);
    void setControlColors(hControl handle, const uint32_t colorsTable[]);
    void setControlDefaultColors(hControl handle, uint32_t colorsTable[]);
    void setControlData(hControl handle, void* data);

    void setClearRefreshFlag(hControl handle);

    void setModulesControlDestroyPoint();
    void destroyModulesControls();
    void freeControlResources(int8_t controlsTableIndex);

    // jpg/png
    uint8_t readImgFromSd(char* path, uint32_t address, int16_t max_w, int16_t max_h);
    void readImgFromMemory(uint8_t* data, uint32_t size);
    uint8_t isImgLoaded() { return img.status == 3; }
    uint8_t getImgLoadState() { return img.status; }

    void scheduleScreenShot(int timeSec);
    void doScreenShot();

    void hideAllControls();

    // debug
    void printActualControlTableContent();
    void controlIdToString(uint8_t id, char* string);

    // hardware
    void setBacklightBrightness(uint8_t value);
    void setRotate(uint8_t value);

    void disable() { state = 0; }
    void enable() { state = 1; }
    void clear();

    void turnOn();
    void turnOff();

    void setTheme(uint8_t index);
    void setCustomTheme(const Theme& customTheme);
    void setFont(uint8_t index);
    bool loadCustomFontFromSD(FileSystem* fs, const char* fontFilePath);


    // A frame drawn outside the controls, such as the test screens: the
    // API_* calls between the two make up the frame, and showScreen() puts
    // it on screen before it returns.
    void beginScreen();
    void showScreen();

    DisplayDriver* getDisplayDriver() { return displayDriver; }
    // The frame that was composed last, for checking what reached the chip.
    const uint32_t* composedFrame(uint32_t& words) const;

    // With a Screen: redraw everything on every frame instead of only the
    // boxes that changed (to compare the two).
    void setRedrawAll(bool all) { redrawAll = all; }

    Theme& getTheme() { return *((Theme*)theme); }


  private:

    bool readyForFrame();
    void renderFrame(uint32_t buildBudgetUs, uint32_t uploadWords);
    void buildControl(hControl handle);
    uint32_t composeFrame();
    void showFrame(uint32_t count, uint32_t uploadWords);
    void composeScreen();
    void measureControl(cDisplayControl* control);
    void drawControl(cDisplayControl* control);
    void addDirty(const ScreenRect& box);
    void addDirtyTiles(cDisplayControl* control);
    void forgetControl(cDisplayControl* control);
    void continueUpload(uint32_t maxWords);
    void findChangedRuns(uint32_t count);
    void forgetChipLists();
    void waitForChip();
    void bindFonts();
    void beginDirectScreen();
    void showDirectScreen();
    int8_t takeFragment();
    void releaseFragment(cDisplayControl* control);
    static const uint8_t* fontMetrics(uint8_t handle);

    void loadFont(const CompressedFontData* fontsData, uint8_t fontCount);
    uint8_t* decompressFont(const CompressedFontData* compressedFontData);

    DisplayDriver* displayDriver;
    Screen* screen;
    Timer* timer;

    // Boxes of the screen to draw again at the next composition.
    static const uint8_t kMaxDirty = 24;
    ScreenRect dirty[kMaxDirty];
    uint8_t dirtyCount;
    // Everything is to be drawn again (a test screen covered it).
    bool screenStale;
    bool redrawAll;
    uint32_t drawnBackground;
    const Theme* theme;

    uint8_t state;

    cDisplayControl* controlsTable[controlsCount];
    // Set when the frame has to be composed again although no control is
    // waiting to be built.
    bool composePending;
    uint16_t composedWords;
    // A frame is spread over several passes of the main loop: first the
    // queued controls up to frameQueueEnd are built, then the changed
    // stretches of the composed frame are sent, and then the chip is told to
    // swap its lists.
    static const uint8_t kMaxUploadRuns = 24;
    struct UploadRun
    {
        uint16_t start;
        uint16_t end;
    };
    bool frameBuilding;
    uint8_t frameQueueEnd;
    UploadRun uploadRuns[kMaxUploadRuns];
    uint8_t uploadRunCount;
    uint8_t uploadRun;
    uint16_t uploadNext;
    // The frame in frameWords is still on its way to the chip.
    bool uploadSwaps;
    bool swapInFlight;
    uint32_t swapPolledAt;
    // Which of the chip's two display-list buffers the next frame goes to,
    // and how many words of each are known (see chipLists in display.cpp).
    uint8_t backList;
    uint16_t chipListWords[2];

    hControl refreshQueue[controlsRefreshQueueSize]; // FIFO
    uint8_t refreshQueueTop;
    uint8_t refreshQueueBott;

    int8_t destroyPoint;

    uint32_t memoryUsed;
    uint32_t lastMemoryUsed;

    uint8_t fontsCount;
    int8_t controls_count;

    uint8_t updateDisplaySettings;

    uint8_t backlightBrightness;
    uint8_t lastBacklightBrightness;

    uint8_t rotateValue;
    uint8_t lastRotateValue;

    // png/jpg
    uint8_t loadImage;

    struct imgLoader
    {
        imgLoader() : status(0), loadProgress(0), progressMax(0) {}

        uint8_t status; // 0-1-2-3
        uint8_t loadProgress;
        uint32_t progressMax;
        uint8_t type;
        uint8_t* data;
        uint32_t size;

        uint32_t address;

    } img;

    bool screenShotscheduled;
    uint32_t screenShotTimer;
};

extern uint32_t InfoViewerJpegAddress;
extern cDisplay display;

#endif
