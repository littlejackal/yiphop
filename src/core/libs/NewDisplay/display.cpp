#include "yiphopLog.h"
#include <stdlib.h>
#include <stdio.h>
#include "ByteSwap.h"
#include <inttypes.h>
#include <string.h>

#include "DisplayList.h"
#include "FT812.h"

#include "DisplayDriver.h"
#include "Platform.h"
#include "SdTextFile.h"
#include "interruptsControl.h"
#include "Themes.h"
#include "TrackerImpl.h"
#include "display.h"
#include "displayListCanvas.h"
#include "FT812Trace.h"
#include "displayBench.h"
#include "canvasText.h"
#include "elapsedMillis.h"

#include "polyassert.h"

// FONTS
#include "RobotoMono-Bold_17_L4.h"
#include "RobotoMono-Light_14_L4.h"
#include "RobotoMono-Light_17_L4.h"
#include "RobotoMono-Regular_12_L4.h"
#include "RobotoMono-Regular_14_L4.h"

// BITMAPS
#include "CompressionRLE.h"
#include "images/arrowIcons.h"
#include "images/songIcons.h"
#include "log.h"
#include <cr_section_macros.h>


static const int kMaxFontBufferSize = 22396;
__NOINIT(EXTERNAL_RAM) uint8_t decompressedFontsCommonBuffer[kMaxFontBufferSize];

const uint8_t displayFontCount = 5;

// clang-format off

const CompressedFontData fontsData1[displayFontCount] =
{
    {
      Roboto_Mono_Light_14_L4_compressed,
      sizeof(Roboto_Mono_Light_14_L4_compressed) / sizeof(Roboto_Mono_Light_14_L4_compressed[0])
    },
    {
      Roboto_Mono_Light_17_L4_compressed,
      sizeof(Roboto_Mono_Light_17_L4_compressed) / sizeof(Roboto_Mono_Light_17_L4_compressed[0])
    },
    {
      Roboto_Mono_Regular_14_L4_compressed,
      sizeof(Roboto_Mono_Regular_14_L4_compressed) / sizeof(Roboto_Mono_Regular_14_L4_compressed[0])
    },
    {
      Roboto_Mono_Bold_17_L4_compressed,
      sizeof(Roboto_Mono_Bold_17_L4_compressed) / sizeof(Roboto_Mono_Bold_17_L4_compressed[0])
    },
    {
      Roboto_Mono_Regular_12_L4_compressed,
      sizeof(Roboto_Mono_Regular_12_L4_compressed) / sizeof(Roboto_Mono_Regular_12_L4_compressed[0])
    },
};

// clang-format on
__NOINIT(EXTERNAL_RAM)
strFont fonts[displayFontCount];

const strBitmap bitmaps[displayBitmapsCount] = {

    { playIcon20x20, 110000, 200, 20, 20, L4, 10 },
    { loopIcon20x20, 110500, 200, 20, 20, L4, 10 },

    { doubleArrowL, 111000, 135, 18, 15, L4, 9 },
    { doubleArrowR, 111150, 135, 18, 15, L4, 9 },
    { arrowU, 111300, 64, 16, 8, L4, 8 },
    { arrowD, 111400, 64, 16, 8, L4, 8 },

};

uint32_t InfoViewerJpegAddress = 350000;

namespace
{
// For YIPHOP_FT812, in enControlId order.
const char* const controlNames[] = {
    "bar",
    "bgLabel",
    "frame",
    "edit",
    "img",
    "label",
    "horizontalBar",
    "lineIndicator",
    "list",
    "keyboard",
    "notePopup",
    "multiLabel",
    "paramValueList",
    "points",
    "processingPopup",
    "progressCursor",
    "simpleText",
    "slicePoints",
    "songPlayer",
    "spectrum",
    "startScreen",
    "template",
    "textBox",
    "textPopup",
    "tracker",
    "wtProgress",
    "arrangement",
    "battery",
    "boxMenu",
    "imgList",
    "imgGrid",
    "simpleBox",
    "notesKeyboard",
};
const uint32_t kFragmentWords = 2048;
const uint32_t kFrameWords = 2048;
// The most the controls of one frame may take, as before: the chip's list
// holds 8192 bytes and the frame adds four words of its own.
const uint32_t kFrameControlBytes = 8172;
// Limits on what one pass of the main loop spends on the display: under
// half a millisecond of sending, or no new control build once a millisecond
// has gone into building.
const uint32_t kUploadWordsPerPass = 320;
const uint32_t kBuildBudgetUs = 1000;
// A stretch of at least this many words is worth sending in the background
// where the driver can do that.
const uint32_t kBackgroundWords = 48;
const uint8_t kFirstRomFont = 16;
const uint8_t kLastRomFont = 31;
const uint8_t kRomFontsKept = 2;
const uint32_t kRomFontTablePointer = 0x2FFFFC;
const uint32_t kRomFontBlockSize = 148;
// Room for the display lists of all controls that exist at one time, shown
// or not. A full frame is at most 2043 words; the rest is for hidden controls
// and for the holes that lists leave behind when they grow.
#ifndef DISPLAY_ARENA_WORDS
#define DISPLAY_ARENA_WORDS 14336
#endif
const uint32_t kArenaWords = DISPLAY_ARENA_WORDS;

// External RAM because DTC RAM is full; all of this is only touched from the
// main loop.
__NOINIT(EXTERNAL_RAM) uint32_t arenaWords[kArenaWords];
__NOINIT(EXTERNAL_RAM) uint32_t buildWords[kFragmentWords];
__NOINIT(EXTERNAL_RAM) uint32_t frameWords[kFrameWords];
// What the chip's two display-list buffers hold. It keeps both, shows one
// and lets the other be written, so a new frame only has to send what
// differs from the frame before the one on screen.
__NOINIT(EXTERNAL_RAM) uint32_t chipLists[2][kFrameWords];
uint8_t romFontMetrics[kRomFontsKept][displayList::kFontMetricsSize];
uint8_t romFontKept[kRomFontsKept];
uint8_t romFontNext = 0;

// The display lists of the controls, packed into one block of memory. A list
// that grows beyond its place moves to the end; when the end is reached, the
// lists are packed again.
class FragmentArena
{
  public:
    FragmentArena() : used(0), taken(), offset(), size(), capacity() {}
  private:
  public:
    int8_t take()
    {
        for (uint8_t i = 0; i < controlsCount; i++)
        {
            if (!taken[i])
            {
                taken[i] = true;
                size[i] = 0;
                capacity[i] = 0;
                return i;
            }
        }
        return -1;
    }

    void release(int8_t slot)
    {
        if (slot >= 0)
        {
            taken[slot] = false;
            size[slot] = 0;
            capacity[slot] = 0;
        }
    }

    // Returns false when the list cannot be kept; the slot is then empty.
    bool store(int8_t slot, const uint32_t* words, uint16_t count)
    {
        if (slot < 0)
        {
            return false;
        }
        if (count > capacity[slot])
        {
            capacity[slot] = 0;
            size[slot] = 0;
            // Lists that grew once tend to grow again, by a little.
            uint32_t wanted = count + count / 8;
            if (used + wanted > kArenaWords)
            {
                pack();
            }
            if (used + wanted > kArenaWords)
            {
                wanted = count;
            }
            if (used + wanted > kArenaWords)
            {
                return false;
            }
            offset[slot] = used;
            capacity[slot] = wanted;
            used += wanted;
        }
        memcpy(&arenaWords[offset[slot]], words, count * sizeof(uint32_t));
        size[slot] = count;
        return true;
    }

    const uint32_t* words(int8_t slot) const { return &arenaWords[offset[slot]]; }

    // Whether the slot already holds exactly this list.
    bool holds(int8_t slot, const uint32_t* list, uint16_t count) const
    {
        return slot >= 0 && size[slot] == count && capacity[slot] != 0 &&
               memcmp(&arenaWords[offset[slot]], list, count * sizeof(uint32_t)) == 0;
    }

  private:
    void pack()
    {
        uint32_t packed = 0;
        uint32_t from = 0;
        while (true)
        {
            int8_t next = -1;
            for (uint8_t i = 0; i < controlsCount; i++)
            {
                bool live = taken[i] && capacity[i] != 0 && offset[i] >= from;
                if (live && (next < 0 || offset[i] < offset[next]))
                {
                    next = i;
                }
            }
            if (next < 0)
            {
                break;
            }
            from = offset[next] + capacity[next];
            memmove(&arenaWords[packed], &arenaWords[offset[next]], size[next] * sizeof(uint32_t));
            offset[next] = packed;
            capacity[next] = size[next];
            packed += size[next];
        }
        used = packed;
    }

    uint32_t used;
    bool taken[controlsCount];
    uint16_t offset[controlsCount];
    uint16_t size[controlsCount];
    uint16_t capacity[controlsCount];
};

FragmentArena fragments;

// Holds a virtual clock while the display works (Timer::holdTime).
class TimeHold
{
  public:
    explicit TimeHold(Timer* timer) : timer(timer)
    {
        if (timer != NULL)
            timer->holdTime(true);
    }
    ~TimeHold()
    {
        if (timer != NULL)
            timer->holdTime(false);
    }

  private:
    Timer* timer;
};
} // namespace

strGetProps getProps;
cDisplay display;
FileSystem::FileHandle imgFile;

cDisplay::cDisplay()
    : screen(NULL),
      dirtyCount(0),
      screenStale(true),
      redrawAll(false),
      drawnBackground(0),
      state(1),
      controlsTable(),
      composePending(false),
      composedWords(0),
      frameBuilding(false),
      frameQueueEnd(0),
      uploadRunCount(0),
      uploadRun(0),
      uploadNext(0),
      uploadSwaps(false),
      swapInFlight(false),
      swapPolledAt(0),
      backList(0),
      chipListWords(),
      destroyPoint(0),
      memoryUsed(0),
      lastMemoryUsed(0),
      fontsCount(displayFontCount),
      controls_count(0),
      updateDisplaySettings(0),
      backlightBrightness(255),
      lastBacklightBrightness(255),
      rotateValue(1),
      lastRotateValue(1),
      loadImage(0),
      screenShotscheduled(false),
      screenShotTimer(false)
{
    theme = &themeDefault;
}

void cDisplay::loadFont(const CompressedFontData* fontsData, uint8_t fontCount)
{
    uint16_t char_num;
    for (uint8_t i = 0; i < fontCount; i++)
    {
        uint8_t* decompressedFontData = decompressFont(&fontsData[i]);

        char_num = 0;
        for (int cha = 0; cha < 128; cha++)
        {
            if (decompressedFontData[cha])
            {
                char_num++;
            }
        }

        memcpy(fonts[i].data, decompressedFontData, sizeof(fonts[i].data));
        fonts[i].format = decompressedFontData[128];
        fonts[i].linestride = decompressedFontData[132];
        fonts[i].width = decompressedFontData[136];
        fonts[i].height = decompressedFontData[140];

        fonts[i].size = char_num * fonts[i].linestride * fonts[i].height + 148;
        fonts[i].handle = i + 1;

        fonts[i].address = (i == 0 ? 0 : fonts[i - 1].address + fonts[i - 1].size);
        int rest = fonts[i].address % 4;
        fonts[i].address = fonts[i].address + (4 - rest);

        fonts[i].source = fonts[i].address + 148;

        displayDriver->writeFontRAMG(decompressedFontData, fonts[i].size, fonts[i].address);
    }

    bindFonts();
}

// Points the bitmap handles of the fonts at their glyphs. The chip keeps
// what a displayed list sets for a handle, so one blank frame does it.
void cDisplay::bindFonts()
{
    if (screen == NULL)
    {
        beginScreen();
        API_CLEAR_COLOR(0x000000);
        API_CLEAR(1, 1, 1);
    }
    else
    {
        beginDirectScreen();
    }

    for (uint8_t i = 0; i < displayFontCount; i++)
    {
        uint8_t firstCharacter = 0;
        while (!fonts[i].data[firstCharacter] && firstCharacter < 127)
        {
            firstCharacter++;
        }

        // The same words as the coprocessor's CMD_SETFONT2 writes: the
        // source is moved back by the glyphs the font leaves out at its
        // start, so that a cell number is a character code.
        const int32_t source =
          fonts[i].source - firstCharacter * fonts[i].linestride * fonts[i].height;
        if (screen != NULL)
        {
            screen->setFont(fonts[i].handle, (uint32_t)source,
                            (Canvas::BitmapFormat)fonts[i].format, fonts[i].linestride,
                            fonts[i].width, fonts[i].height);
            continue;
        }
        API_BITMAP_HANDLE(fonts[i].handle);
        API_BITMAP_SOURCE((uint32_t)source);
        API_BITMAP_LAYOUT_H(0, 0);
        API_BITMAP_LAYOUT(fonts[i].format, fonts[i].linestride, fonts[i].height);
        API_BITMAP_SIZE_H(0, 0);
        API_BITMAP_SIZE(NEAREST, BORDER, BORDER, fonts[i].width, fonts[i].height);
    }

    if (screen == NULL)
        showScreen();
    else
        showDirectScreen();

    for (hControl handle = 0; handle < controlsCount; handle++)
    {
        if (controlsTable[handle] != NULL && controlsTable[handle]->refresh)
        {
            refreshControl(handle);
        }
    }
}

// On the screen path, frames outside the controls (start-up, blank) are
// drawn straight into the frame: from the reset state, cleared to black.
void cDisplay::beginDirectScreen()
{
    ScreenRect all = { 0, 0, Screen::kWidth, Screen::kHeight };
    screen->setLimit(all);
    screen->resetState(0);
    screen->clear();
}

void cDisplay::showDirectScreen()
{
    ScreenRect all = { 0, 0, Screen::kWidth, Screen::kHeight };
    displayDriver->presentScreen(&all, 1);
    // The controls are drawn over it in full at the next composition.
    screenStale = true;
}

void cDisplay::beginScreen()
{
    while (!displayDriver->isDisplayListWriteDone())
    {
    }
    if (uploadSwaps)
    {
        // A frame of the controls was on its way. Part of it may have
        // reached the chip, so what its list holds is no longer known.
        uploadSwaps = false;
        uploadRun = uploadRunCount;
        forgetChipLists();
        composePending = true;
    }
    displayList::capture(frameWords, kFrameWords - 1);
}

void cDisplay::showScreen()
{
    TimeHold hold(timer);
    displayBench::Timed timed(displayBench::kDisplay);
    uint32_t count = displayList::finish();
    frameWords[count++] = FT_DISPLAY();
    composedWords = count;

    if (screen != NULL)
    {
        ScreenRect all = { 0, 0, Screen::kWidth, Screen::kHeight };
        screen->setLimit(all);
        // As the chip shows a list: from its reset state.
        screen->resetState(0);
        screen->drawList(frameWords, count);
        displayDriver->presentScreen(&all, 1);
        // The controls are drawn over it in full at the next composition.
        screenStale = true;
        return;
    }

    waitForChip();
    displayDriver->writeDisplayList(0, frameWords, count);
    memcpy(chipLists[backList], frameWords, count * 4);
    if (count > chipListWords[backList])
    {
        chipListWords[backList] = count;
    }
    displayDriver->swapDisplayList();
    swapInFlight = true;
    swapPolledAt = timer->millis();
    backList ^= 1;
}

// Blocks until the list memory may be written: the coprocessor is done with
// any list of its own and the last swap has happened.
void cDisplay::waitForChip()
{
    // A swap happens at the panel's next frame. With the panel switched off
    // there is none; do not hang then.
    const uint32_t kSwapTimeoutMs = 100;

    if (displayList::coprocessorDrew)
    {
        displayDriver->awaitCoProEmpty();
        displayList::coprocessorDrew = false;
        forgetChipLists();
        swapInFlight = true;
    }
    const uint32_t startedMs = timer->millis();
    while (swapInFlight && displayDriver->isDisplayListSwapPending() &&
           timer->millis() - startedMs < kSwapTimeoutMs)
    {
    }
    swapInFlight = false;
}

void cDisplay::begin(DisplayDriver* displayDriver, Timer* timer)
{
    ft812Trace::setOwnerNames(controlNames, sizeof(controlNames) / sizeof(controlNames[0]));
    this->displayDriver = displayDriver;
    cDisplayControl::setDisplayDriver(displayDriver);
    screen = displayDriver->getScreen();

    this->timer = timer;

    refreshQueueTop = 0;
    refreshQueueBott = 0;
    composePending = false;
    frameBuilding = false;
    uploadNext = 0;
    uploadRun = 0;
    uploadRunCount = 0;
    uploadSwaps = false;
    swapInFlight = false;
    swapPolledAt = 0;
    backList = 0;
    forgetChipLists();
    displayList::setFontMetrics(fontMetrics);
    setTheme(0);

    // ####################################
    for (uint8_t i = 0; i < displayBitmapsCount; i++)
    {
        displayDriver->writeDataRAMG(bitmaps[i].data, bitmaps[i].source, bitmaps[i].address);
    }

    loadFont(fontsData1, displayFontCount);

    // ####################################

    // Start screen: the product name, in the largest built-in font (handle 4,
    // Roboto Mono Bold 17).
    if (screen != NULL)
    {
        beginDirectScreen();
        screen->setColor(0xFFFFFF);
        drawText(*screen, 800 / 2, 480 / 2, fonts[3].handle, OPT_CENTER, "yiphop");
        showDirectScreen();
    }
    else
    {
        beginScreen();

        API_CLEAR_COLOR(0x000000);
        API_CLEAR(1, 1, 1);

        API_VERTEX_FORMAT(0);

        API_COLOR(0xFFFFFF);
        API_CMD_TEXT(800 / 2, 480 / 2, fonts[3].handle, OPT_CENTER, "yiphop");

        showScreen();
    }
}

//=================================================================================================
//=================================================================================================

// elapsedMillis printTajner;

void cDisplay::update()
{
    if (!state)
        return;
    TimeHold hold(timer);
    displayBench::Timed timed(displayBench::kDisplay);

    if (updateDisplaySettings)
    {
        updateDisplaySettings = 0;

        if (backlightBrightness != lastBacklightBrightness)
        {
            lastBacklightBrightness = backlightBrightness;
            displayDriver->setBrightness(backlightBrightness);
        }
        if (rotateValue != lastRotateValue)
        {
            lastRotateValue = rotateValue;
            displayDriver->setRotation(rotateValue);
        }
    }

    if (screenShotscheduled && timer->millis() > screenShotTimer)
    {
        screenShotscheduled = false;
        processDisplayUpdateImmediate();
        doScreenShot();
    }

    if (loadImage) // todo
    {
        FileSystem* fileSystem = TrackerImpl::getInstance()->getPlatform()->getFileSystem();

        if (!displayDriver->isCoProEmpty())
            return;

        if (img.status == 1)
        {
            if (fileSystem->getFileAvailable(imgFile))
            {
                int32_t readBytes = 0;
                uint8_t currentBuffer[imgBufforSize];
                readBytes = fileSystem->readFile(currentBuffer, imgBufforSize, imgFile);

                if (readBytes < 0)
                {
                    fileSystem->closeFile(imgFile, false);
                    img.status = 0;
                    img.loadProgress = 0;
                    loadImage = 0;
                    return;
                }

                if (img.loadProgress == 0)
                {
                    displayDriver->beginCoProListNoCheck();
                    API_CMD_LOADIMAGE(img.address, OPT_NODL);
                    displayDriver->endCoProList();
                }

                if (readBytes < imgBufforSize)
                {
                    // eof
                    displayDriver->writeDataToCMD(currentBuffer, readBytes);
                    // API_LIB_WriteDataRAMG(currentBuffer, readBytes, img.address +
                    // img.loadProgress*imgBufforSize);
                    fileSystem->closeFile(imgFile, false);
                    img.status = 2;
                }
                else
                {
                    displayDriver->writeDataToCMD(currentBuffer, imgBufforSize);
                    // API_LIB_WriteDataRAMG(currentBuffer, imgBufforSize, img.address +
                    // img.loadProgress*imgBufforSize);
                }
                // API_LIB_WriteDataToCMD(currentBuffer,imgBufforSize);
                // API_CMD_LOADIMAGE(img.address, OPT_NODL);

                img.loadProgress++;

                return;
            }
            else
            {
                fileSystem->closeFile(imgFile, false);
                img.status = 0;
                img.loadProgress = 0;
                loadImage = 0;
            }
        }
        else if (img.status == 2)
        {
            displayDriver->beginCoProList();
            API_CMD_GETPROPS(0, 0, 0); // 3 dummy 32-bit values
            displayDriver->endCoProList();
            displayDriver->awaitCoProEmpty();

            displayDriver->getImgProps(getProps.End_Address, getProps.Width, getProps.Height);

            img.status = 3;
            loadImage = 0;
        }
    }

    //=================================================================================================
    //=================================================================================================


    if (uploadSwaps)
    {
        continueUpload(kUploadWordsPerPass);
        return;
    }
    // Nothing to draw: leave the chip alone.
    if (!frameBuilding && refreshQueueTop == refreshQueueBott && !composePending)
    {
        return;
    }
    if (!frameBuilding && !readyForFrame())
    {
        return;
    }
    // Sending starts on the next pass, so that this one is not held up by
    // both building and sending.
    renderFrame(kBuildBudgetUs, 0);
}

const uint8_t* cDisplay::fontMetrics(uint8_t handle)
{
    if (handle >= 1 && handle <= displayFontCount)
    {
        return fonts[handle - 1].data;
    }
    if (handle < kFirstRomFont || handle > kLastRomFont)
    {
        return NULL;
    }
    for (uint8_t i = 0; i < kRomFontsKept; i++)
    {
        if (romFontKept[i] == handle)
        {
            return romFontMetrics[i];
        }
    }
    uint8_t kept = romFontNext;
    romFontNext = (romFontNext + 1) % kRomFontsKept;
    uint8_t pointer[4];
    display.displayDriver->readDataRAMG(pointer, sizeof(pointer), kRomFontTablePointer);
    uint32_t table =
      pointer[0] | (pointer[1] << 8) | (pointer[2] << 16) | ((uint32_t)pointer[3] << 24);
    display.displayDriver->readDataRAMG(romFontMetrics[kept],
                                        sizeof(romFontMetrics[kept]),
                                        table + (handle - kFirstRomFont) * kRomFontBlockSize);
    romFontKept[kept] = handle;
    return romFontMetrics[kept];
}


const uint32_t* cDisplay::composedFrame(uint32_t& words) const
{
    words = composedWords;
    return frameWords;
}

void cDisplay::forgetChipLists()
{
    chipListWords[0] = 0;
    chipListWords[1] = 0;
}

// The list memory may be written once the coprocessor is done with any list
// of its own and the previous swap has happened.
bool cDisplay::readyForFrame()
{
    if (displayList::coprocessorDrew)
    {
        if (!displayDriver->isCoProEmpty())
        {
            return false;
        }
        displayList::coprocessorDrew = false;
        forgetChipLists();
        swapInFlight = true;
    }
    if (swapInFlight)
    {
        // A swap waits for the panel's next frame, up to 20 ms away; asking
        // the chip on every pass of the main loop would cost more than the
        // rest of the loop.
        uint32_t nowMs = timer->millis();
        if (nowMs == swapPolledAt)
        {
            return false;
        }
        swapPolledAt = nowMs;
        bool pending = displayDriver->isDisplayListSwapPending();
        if (pending)
        {
            return false;
        }
        swapInFlight = false;
    }
    return true;
}

// Builds the controls that wait in the queue, composes the frame and starts
// to send it. The work is spread over passes of the main loop so that no pass
// is held up for long; pass no limits to do it all at once.
void cDisplay::renderFrame(uint32_t buildBudgetUs, uint32_t uploadWords)
{
    if (!frameBuilding)
    {
        // A control that asks to be refreshed again while it is built (an
        // animation) waits for the next frame.
        frameQueueEnd = refreshQueueTop;
        frameBuilding = true;
    }
    const uint32_t startedUs = timer->micros();
    while (refreshQueueBott != frameQueueEnd)
    {
        if (timer->micros() - startedUs >= buildBudgetUs)
        {
            return;
        }
        hControl handle = refreshQueue[refreshQueueBott];
        refreshQueueBott++;
        if (refreshQueueBott >= controlsRefreshQueueSize)
        {
            refreshQueueBott = 0;
        }
        if (handle >= 0 && handle < controlsCount && controlsTable[handle] != NULL)
        {
            buildControl(handle);
        }
    }
    frameBuilding = false;
    composePending = false;

    if (screen != NULL)
    {
        // Composing draws the controls' own data into pixels: the audio may
        // run meanwhile.
        AudioAllowed allowed;
        composeScreen();
        return;
    }

    // The chip may have become busy while the controls were built.
    if (displayList::coprocessorDrew)
    {
        composePending = true;
        return;
    }

    uint32_t words = composeFrame();
    showFrame(words, uploadWords);
}

// Tiles of the screen for TileMap: 32 x 16 pixels, 25 x 30 of them.
static const int16_t kTileW = 32;
static const int16_t kTileH = 16;
static const int16_t kTilesX = Screen::kWidth / kTileW;
static const int16_t kTilesY = Screen::kHeight / kTileH;
static const int16_t kTiles = kTilesX * kTilesY;

// A control's fingerprint per tile, from its last build, and the tiles
// that changed since it was last composed.
struct TileMap
{
    uint64_t hash[kTiles];
    uint32_t changed[(kTiles + 31) / 32];
    // hash holds a build of the control as it is on screen.
    bool valid;
    // The whole control is to be drawn again.
    bool all;
};

namespace
{
uint64_t mix64(uint64_t h, uint64_t v)
{
    h ^= v;
    h *= 0x9E3779B97F4A7C15ULL;
    return h ^ (h >> 29);
}

// A Canvas that draws nothing. It keeps a fingerprint of the calls made on
// it, in order: two draws with the same fingerprint draw the same pixels,
// unless what a bitmap's memory holds changed in between, which the list
// path does not see either. Given a tile array, it also keeps one per
// tile, of the calls that can touch that tile and the state they were
// made in (a conservative box for each call), so that the tiles that
// changed can be found.
class HashCanvas : public Canvas
{
  public:
    explicit HashCanvas(uint64_t* tiles = NULL) : hash(0x6A09E667F3BCC908ULL), tiles(tiles), depth(0)
    {
        if (tiles != NULL)
        {
            for (int16_t i = 0; i < kTiles; i++)
            {
                tiles[i] = 0x6A09E667F3BCC908ULL;
            }
        }
        // The reset state.
        s.rgb = 0xFFFFFF;
        s.alpha = 255;
        s.lineWidth = 16;
        s.pointSize = 16;
        s.clipX = 0;
        s.clipY = 0;
        s.clipW = 2048;
        s.clipH = 2048;
        s.blend = (kSrcAlpha << 4) | kOneMinusSrcAlpha;
        stateChanged();
    }
    uint64_t value() const { return hash; }

    virtual void save()
    {
        call(1, 0);
        if (depth < kDepth)
        {
            stack[depth] = s;
        }
        depth++;
    }
    virtual void restore()
    {
        call(2, 0);
        if (depth > 0)
        {
            depth--;
            if (depth < kDepth)
            {
                s = stack[depth];
            }
            stateChanged();
        }
    }
    virtual void setColor(uint32_t rgb) { call(3, rgb); s.rgb = rgb & 0xFFFFFF; stateChanged(); }
    virtual void setAlpha(uint8_t alpha) { call(4, alpha); s.alpha = alpha; stateChanged(); }
    virtual void setLineWidth(uint16_t w) { call(5, w); s.lineWidth = w; stateChanged(); }
    virtual void setPointSize(uint16_t p) { call(6, p); s.pointSize = p; stateChanged(); }
    virtual void setClip(int16_t x, int16_t y, uint16_t w, uint16_t h)
    {
        call(7, pack(x, y) ^ ((uint64_t)pack(w, h) << 32));
        s.clipX = x; s.clipY = y; s.clipW = w; s.clipH = h;
        stateChanged();
    }
    virtual void setBlend(BlendFactor src, BlendFactor dst)
    {
        call(8, ((uint32_t)src << 4) | dst);
        s.blend = (uint8_t)(((uint32_t)src << 4) | dst);
        stateChanged();
    }
    virtual void rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
    {
        uint64_t c = call(9, pack(x0, y0) ^ ((uint64_t)pack(x1, y1) << 32));
        int16_t m = (int16_t)(s.lineWidth / 16 + 2);
        touch(c, minOf(x0, x1) - m, minOf(y0, y1) - m, maxOf(x0, x1) + m + 1, maxOf(y0, y1) + m + 1);
    }
    virtual void point(int16_t x, int16_t y)
    {
        uint64_t c = call(10, pack(x, y));
        int16_t m = (int16_t)(s.pointSize / 16 + 2);
        touch(c, x - m, y - m, x + m + 1, y + m + 1);
    }
    virtual void line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
    {
        uint64_t c = call(11, pack(x0, y0) ^ ((uint64_t)pack(x1, y1) << 32));
        int16_t m = (int16_t)(s.lineWidth / 16 + 2);
        touch(c, minOf(x0, x1) - m, minOf(y0, y1) - m, maxOf(x0, x1) + m + 1, maxOf(y0, y1) + m + 1);
    }
    virtual void bitmap(int16_t x, int16_t y, uint32_t source, BitmapFormat format,
                        uint16_t width, uint16_t height)
    {
        uint64_t c = call(12, pack(x, y) ^ ((uint64_t)pack(width, height) << 32));
        c = mix64(c, ((uint64_t)format << 32) | source);
        hash = mix64(hash, c);
        touch(c, x - 1, y - 1, x + width + 1, y + height + 1);
    }
    virtual void glyph(int16_t x, int16_t y, uint8_t font, uint8_t cell)
    {
        uint64_t c = call(13, pack(x, y) ^ ((uint64_t)((font << 8) | cell) << 32));
        int16_t w = 64, h = 64;
        cellSize(font, w, h);
        touch(c, x - 1, y - 1, x + w + 1, y + h + 1);
    }
    virtual void glyph270(int16_t x, int16_t y, uint8_t font, uint8_t cell, uint16_t height)
    {
        uint64_t c = call(14, pack(x, y) ^ ((uint64_t)((height << 16) | (font << 8) | cell) << 32));
        touch(c, x - 1, y - 1, x + height + 1, y + height + 1);
    }
    virtual void gradient(int16_t x0, int16_t y0, uint32_t rgb0,
                          int16_t x1, int16_t y1, uint32_t rgb1)
    {
        uint64_t c = call(15, pack(x0, y0) ^ ((uint64_t)pack(x1, y1) << 32));
        c = mix64(c, ((uint64_t)rgb0 << 32) | rgb1);
        hash = mix64(hash, c);
        // Fills the clip area.
        touch(c, 0, 0, Screen::kWidth, Screen::kHeight);
    }

  private:
    struct State
    {
        uint32_t rgb;
        uint8_t alpha;
        uint16_t lineWidth;
        uint16_t pointSize;
        int16_t clipX, clipY;
        uint16_t clipW, clipH;
        uint8_t blend;
    };
    static const uint8_t kDepth = 8;

    uint64_t hash;
    uint64_t* tiles;
    State s;
    uint64_t stateHash;
    State stack[kDepth];
    uint8_t depth;

    static uint32_t pack(int32_t a, int32_t b) { return ((uint32_t)a << 16) | ((uint32_t)b & 0xFFFF); }
    static int16_t minOf(int16_t a, int16_t b) { return a < b ? a : b; }
    static int16_t maxOf(int16_t a, int16_t b) { return a > b ? a : b; }

    // Mixes a call into the whole fingerprint and returns its own hash.
    uint64_t call(uint32_t op, uint64_t args)
    {
        uint64_t c = mix64((uint64_t)op << 56, args);
        hash = mix64(hash, c);
        return c;
    }
    void stateChanged()
    {
        uint64_t h = mix64(s.rgb, ((uint64_t)s.alpha << 32) | ((uint32_t)s.lineWidth << 16) | s.pointSize);
        h = mix64(h, pack(s.clipX, s.clipY) ^ ((uint64_t)pack(s.clipW, s.clipH) << 32));
        stateHash = mix64(h, s.blend);
    }
    // The tiles the box (within the clip) overlaps take the call and the
    // state it was made in.
    void touch(uint64_t c, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
    {
        if (tiles == NULL)
        {
            return;
        }
        if (x0 < s.clipX) x0 = s.clipX;
        if (y0 < s.clipY) y0 = s.clipY;
        if (x1 > (int32_t)s.clipX + s.clipW) x1 = (int32_t)s.clipX + s.clipW;
        if (y1 > (int32_t)s.clipY + s.clipH) y1 = (int32_t)s.clipY + s.clipH;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > Screen::kWidth) x1 = Screen::kWidth;
        if (y1 > Screen::kHeight) y1 = Screen::kHeight;
        if (x0 >= x1 || y0 >= y1)
        {
            return;
        }
        const uint64_t v = c ^ stateHash;
        for (int32_t ty = y0 / kTileH; ty <= (y1 - 1) / kTileH; ty++)
        {
            uint64_t* row = &tiles[ty * kTilesX];
            for (int32_t tx = x0 / kTileW; tx <= (x1 - 1) / kTileW; tx++)
            {
                row[tx] = mix64(row[tx], v);
            }
        }
    }
    static void cellSize(uint8_t handle, int16_t& w, int16_t& h)
    {
        for (uint8_t i = 0; i < displayFontCount; i++)
        {
            if (fonts[i].handle == handle)
            {
                w = (int16_t)fonts[i].width;
                h = (int16_t)fonts[i].height;
                return;
            }
        }
    }
};

// Controls covering at least this much of the screen get a TileMap.
const int32_t kTiledArea = (int32_t)Screen::kWidth * Screen::kHeight / 6;
uint64_t tileScratch[kTiles];
} // namespace

void cDisplay::buildControl(hControl handle)
{
    cDisplayControl* control = controlsTable[handle];

    displayBench::Timed timed(displayBench::kBuild);
    control->advance();

    if (screen != NULL && control->drawsDirectly())
    {
        // Drawn when composed; only its fingerprint is taken here. A rebuild
        // to the same picture is not drawn again. A hidden control is not
        // drawn at all (its data may not be valid then); it is drawn in full
        // when shown.
        if (control->style & controlStyleShow)
        {
            TileMap* map = control->tiles;
            if (map == NULL && control->drawnShown &&
                (int32_t)(control->drawn.x1 - control->drawn.x0) *
                    (control->drawn.y1 - control->drawn.y0) >= kTiledArea)
            {
                map = control->tiles = new TileMap;
                map->valid = false;
                map->all = true;
                memset(map->changed, 0, sizeof(map->changed));
            }
            HashCanvas hashCanvas(map != NULL ? tileScratch : NULL);
            control->draw(hashCanvas);
            const uint64_t hash = hashCanvas.value();
            if (!(control->refresh && hash == control->drawnHash))
            {
                control->changed = true;
                control->drawnHash = hash;
                if (map != NULL)
                {
                    if (!map->valid)
                    {
                        map->all = true;
                    }
                    for (int16_t i = 0; i < kTiles; i++)
                    {
                        if (map->hash[i] != tileScratch[i])
                        {
                            map->changed[i >> 5] |= 1UL << (i & 31);
                            map->hash[i] = tileScratch[i];
                        }
                    }
                    map->valid = true;
                }
            }
        }
        else
        {
            control->changed = true;
            control->drawnHash = 0;
            if (control->tiles != NULL)
            {
                control->tiles->valid = false;
            }
        }
        control->ramSize = 0;
        control->refresh = 1;
        bool shown = (control->style & controlStyleShow) != 0;
        if (control->highPrioRefresh || (control->autoRefresh && shown))
        {
            refreshControl(handle);
        }
        return;
    }

    ft812Trace::setOwner(control->id);
    displayBench::listsBuilt++;
    displayList::capture(buildWords, kFragmentWords);
    if (control->drawsDirectly())
    {
        DisplayListCanvas canvas;
        control->draw(canvas);
        canvas.finish();
    }
    else
    {
        control->update();
    }
    if (!control->drawsDirectly() && control->stagesCount > 1)
    {
        control->update2();
    }
    if (control->stagesCount > 2)
    {
        control->update3();
    }
    if (control->stagesCount > 3)
    {
        control->update4();
    }
    if (control->stagesCount > 4)
    {
        control->update5();
    }
    ft812Trace::setOwner(ft812Trace::kNoOwner);
    uint16_t words = displayList::finish();
    // Animated controls often rebuild to the same picture: nothing to draw
    // again then.
    if (fragments.holds(control->fragment, buildWords, words) && control->refresh)
    {
        bool shown = (control->style & controlStyleShow) != 0;
        if (control->highPrioRefresh || (control->autoRefresh && shown))
        {
            refreshControl(handle);
        }
        return;
    }
    control->changed = true;
    if (!fragments.store(control->fragment, buildWords, words))
    {
        displayList::overflows++;
        words = 0;
    }
    control->ramSize = words * 4;
    control->refresh = 1;

    bool shown = (control->style & controlStyleShow) != 0;
    if (control->highPrioRefresh || (control->autoRefresh && shown))
    {
        refreshControl(handle);
    }
}

uint32_t cDisplay::composeFrame()
{
    uint32_t count = 0;
    frameWords[count++] = (2UL << 24) | (theme->backgroundColor & 0xFFFFFF); // CLEAR_COLOR_RGB
    frameWords[count++] = CLEAR(1, 1, 1);
    frameWords[count++] = VERTEX_FORMAT(0);

    // Controls are drawn in the reverse of the order they were created in.
    uint32_t controlBytes = 0;
    for (int8_t i = controlsCount - 1; i >= 0; i--)
    {
        cDisplayControl* control = controlsTable[i];
        if (control == NULL || !(control->style & controlStyleShow) || !control->refresh)
        {
            continue;
        }
        if (controlBytes + control->ramSize > kFrameControlBytes)
        {
            // Left out, as before; smaller controls after it may still fit.
            displayList::overflows++;
            continue;
        }
        memcpy(&frameWords[count], fragments.words(control->fragment), control->ramSize);
        count += control->ramSize / 4;
        controlBytes += control->ramSize;
    }

    frameWords[count++] = FT_DISPLAY();
    composedWords = count;
    return count;
}

// ---------------------------------------------------------------------------
// Composition into a Screen (M4)
//
// The screen keeps its pixels between frames. A composition finds the boxes
// that changed (where a control was and where it is now, for each control
// that was rebuilt, shown, hidden or destroyed), clears each box and draws
// in it, clipped, the controls that overlap it, in the usual order. Each
// control starts from the reset state, so that it draws the same whether
// the controls before it were drawn or not.

namespace
{
bool overlaps(const ScreenRect& a, const ScreenRect& b)
{
    return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1;
}

int32_t area(const ScreenRect& r)
{
    return (int32_t)(r.x1 - r.x0) * (r.y1 - r.y0);
}

ScreenRect joined(const ScreenRect& a, const ScreenRect& b)
{
    ScreenRect r;
    r.x0 = a.x0 < b.x0 ? a.x0 : b.x0;
    r.y0 = a.y0 < b.y0 ? a.y0 : b.y0;
    r.x1 = a.x1 > b.x1 ? a.x1 : b.x1;
    r.y1 = a.y1 > b.y1 ? a.y1 : b.y1;
    return r;
}
} // namespace

// Adds a box to draw again. Overlapping boxes become one (no pixel is
// drawn twice); when the list is full, the box goes into the one it grows
// least.
void cDisplay::addDirty(const ScreenRect& box)
{
    ScreenRect r = box;
    if (r.x0 < 0) r.x0 = 0;
    if (r.y0 < 0) r.y0 = 0;
    if (r.x1 > Screen::kWidth) r.x1 = Screen::kWidth;
    if (r.y1 > Screen::kHeight) r.y1 = Screen::kHeight;
    if (r.x0 >= r.x1 || r.y0 >= r.y1)
    {
        return;
    }
    bool merged = true;
    while (merged)
    {
        merged = false;
        for (uint8_t i = 0; i < dirtyCount; i++)
        {
            if (overlaps(r, dirty[i]))
            {
                r = joined(r, dirty[i]);
                dirty[i] = dirty[--dirtyCount];
                merged = true;
                break;
            }
        }
    }
    if (dirtyCount < kMaxDirty)
    {
        dirty[dirtyCount++] = r;
        return;
    }
    uint8_t best = 0;
    int32_t bestGrowth = 0;
    for (uint8_t i = 0; i < dirtyCount; i++)
    {
        int32_t growth = area(joined(r, dirty[i])) - area(dirty[i]);
        if (i == 0 || growth < bestGrowth)
        {
            best = i;
            bestGrowth = growth;
        }
    }
    r = joined(r, dirty[best]);
    dirty[best] = dirty[--dirtyCount];
    // The bigger box may now overlap others.
    addDirty(r);
}

// The changed tiles of a control, as boxes: runs along each row of tiles,
// joined with the run above when they span the same columns.
void cDisplay::addDirtyTiles(cDisplayControl* control)
{
    const TileMap* map = control->tiles;
    ScreenRect open[kTilesX];
    uint8_t openCount = 0;
    for (int16_t ty = 0; ty <= kTilesY; ty++)
    {
        ScreenRect runs[kTilesX];
        uint8_t runCount = 0;
        for (int16_t tx = 0; ty < kTilesY && tx < kTilesX; tx++)
        {
            const int16_t i = ty * kTilesX + tx;
            if (!(map->changed[i >> 5] & (1UL << (i & 31))))
            {
                continue;
            }
            if (runCount > 0 && runs[runCount - 1].x1 == tx * kTileW)
            {
                runs[runCount - 1].x1 += kTileW;
                continue;
            }
            ScreenRect r = { (int16_t)(tx * kTileW), (int16_t)(ty * kTileH),
                             (int16_t)(tx * kTileW + kTileW), (int16_t)(ty * kTileH + kTileH) };
            runs[runCount++] = r;
        }
        // Runs that carry on a box above grow it; the other boxes end.
        ScreenRect next[kTilesX];
        uint8_t nextCount = 0;
        for (uint8_t i = 0; i < runCount; i++)
        {
            ScreenRect r = runs[i];
            for (uint8_t j = 0; j < openCount; j++)
            {
                if (open[j].x0 == r.x0 && open[j].x1 == r.x1)
                {
                    r.y0 = open[j].y0;
                    open[j] = open[--openCount];
                    break;
                }
            }
            next[nextCount++] = r;
        }
        for (uint8_t j = 0; j < openCount; j++)
        {
            addDirty(open[j]);
        }
        memcpy(open, next, nextCount * sizeof(ScreenRect));
        openCount = nextCount;
    }
}

// A control about to go: what it covered has to be drawn again.
void cDisplay::forgetControl(cDisplayControl* control)
{
    if (control != NULL && control->drawnShown)
    {
        addDirty(control->drawn);
    }
}

void cDisplay::drawControl(cDisplayControl* control)
{
    screen->resetState(theme->backgroundColor);
    if (control->drawsDirectly())
    {
        // YIPHOP_COVER=1: list the controls drawn directly (porting checks).
        static const bool cover = getenv("YIPHOP_COVER") != NULL;
        if (cover)
        {
            yiphopLog("direct %d\n", (int)control->id);
        }
        control->draw(*screen);
    }
    else if (control->ramSize != 0)
    {
        screen->drawList(fragments.words(control->fragment), control->ramSize / 4);
    }
}

void cDisplay::measureControl(cDisplayControl* control)
{
    displayBench::Timed timed(displayBench::kMeasure);
    ScreenRect all = { 0, 0, Screen::kWidth, Screen::kHeight };
    screen->setLimit(all);
    screen->beginMeasure();
    drawControl(control);
    if (!screen->endMeasure(control->drawn))
    {
        control->drawn.x0 = control->drawn.y0 = control->drawn.x1 = control->drawn.y1 = 0;
    }
}

void cDisplay::composeScreen()
{
    displayBench::Timed timed(displayBench::kCompose);
    const uint32_t background = theme->backgroundColor & 0xFFFFFF;
    bool all = screenStale || redrawAll || background != drawnBackground;
    drawnBackground = background;
    screenStale = false;
    if (all)
    {
        ScreenRect whole = { 0, 0, Screen::kWidth, Screen::kHeight };
        dirtyCount = 0;
        addDirty(whole);
    }

    for (int8_t i = controlsCount - 1; i >= 0; i--)
    {
        cDisplayControl* control = controlsTable[i];
        if (control == NULL)
        {
            continue;
        }
        bool visible = (control->style & controlStyleShow) && control->refresh;
        if (!visible)
        {
            if (control->drawnShown)
            {
                addDirty(control->drawn);
                control->drawnShown = false;
            }
            continue;
        }
        if (all || control->changed || !control->drawnShown)
        {
            TileMap* map = control->drawsDirectly() ? control->tiles : NULL;
            if (!all && control->drawnShown && map != NULL && map->valid && !map->all)
            {
                // Only the tiles whose calls changed.
                addDirtyTiles(control);
                measureControl(control);
            }
            else
            {
                if (control->drawnShown)
                {
                    addDirty(control->drawn);
                }
                measureControl(control);
                addDirty(control->drawn);
            }
            if (map != NULL)
            {
                memset(map->changed, 0, sizeof(map->changed));
                map->all = false;
            }
            control->drawnShown = true;
            control->changed = false;
        }
    }
    if (dirtyCount == 0)
    {
        return;
    }

    displayBench::framesComposed++;
    for (uint8_t d = 0; d < dirtyCount; d++)
    {
        const ScreenRect& box = dirty[d];
        displayBench::pixelsComposed += (uint32_t)(box.x1 - box.x0) * (uint32_t)(box.y1 - box.y0);
        screen->setLimit(box);
        screen->resetState(background);
        screen->clear();
        for (int8_t i = controlsCount - 1; i >= 0; i--)
        {
            cDisplayControl* control = controlsTable[i];
            if (control != NULL && control->drawnShown && overlaps(control->drawn, box))
            {
                if (control->drawsDirectly())
                    displayBench::controlsDirect++;
                else
                    displayBench::controlsFromLists++;
                drawControl(control);
            }
        }
    }
    ScreenRect whole = { 0, 0, Screen::kWidth, Screen::kHeight };
    screen->setLimit(whole);
    displayDriver->presentScreen(dirty, dirtyCount);
    dirtyCount = 0;
}

void cDisplay::showFrame(uint32_t count, uint32_t uploadWords)
{
    const uint8_t frontList = backList ^ 1;
    if (chipListWords[frontList] >= count &&
        memcmp(frameWords, chipLists[frontList], count * 4) == 0)
    {
        // Already on screen. Animated controls often rebuild to the same
        // picture.
        return;
    }

    findChangedRuns(count);
    uploadRun = 0;
    uploadNext = uploadRunCount > 0 ? uploadRuns[0].start : 0;
    uploadSwaps = true;
    continueUpload(uploadWords);
}

// Lists the stretches of the frame that differ from what the chip's back
// list holds, and brings the record of that list up to date. Stretches with
// only a few equal words between them are sent as one: starting another
// costs about as much as sending four words.
void cDisplay::findChangedRuns(uint32_t count)
{
    const uint32_t kJoinGap = 6;
    uint32_t* known = chipLists[backList];
    const uint32_t knownWords = chipListWords[backList];

    uploadRunCount = 0;
    uint32_t i = 0;
    while (i < count)
    {
        if (i < knownWords && frameWords[i] == known[i])
        {
            i++;
            continue;
        }
        uint32_t end = i + 1;
        uint32_t equalWords = 0;
        const bool lastRun = uploadRunCount == kMaxUploadRuns - 1;
        for (uint32_t j = end; j < count && (lastRun || equalWords < kJoinGap); j++)
        {
            if (j < knownWords && frameWords[j] == known[j])
            {
                equalWords++;
            }
            else
            {
                equalWords = 0;
                end = j + 1;
            }
        }
        uploadRuns[uploadRunCount].start = i;
        uploadRuns[uploadRunCount].end = end;
        uploadRunCount++;
        memcpy(&known[i], &frameWords[i], (end - i) * 4);
        i = end;
    }
    if (count > knownWords)
    {
        chipListWords[backList] = count;
    }
}

// Sends the next part of the frame to the list the chip does not show, and
// swaps the lists after the last part.
void cDisplay::continueUpload(uint32_t maxWords)
{
    if (displayList::coprocessorDrew)
    {
        // The coprocessor has written to the same list in the meantime.
        // Start over once it is done.
        uploadRun = uploadRunCount;
        uploadSwaps = false;
        forgetChipLists();
        composePending = true;
        return;
    }

    if (!displayDriver->isDisplayListWriteDone())
    {
        return;
    }

    bool background = displayDriver->writesDisplayListInBackground();
    while (uploadRun < uploadRunCount && maxWords > 0)
    {
        const uint32_t end = uploadRuns[uploadRun].end;
        uint32_t words = end - uploadNext;
        if (background && words >= kBackgroundWords)
        {
            // Goes out on its own; the next pass looks whether it is done.
            displayDriver->startDisplayListWrite(uploadNext * 4, &frameWords[uploadNext], words);
            maxWords = 0;
        }
        else
        {
            if (words > maxWords)
            {
                words = maxWords;
            }
            displayDriver->writeDisplayList(uploadNext * 4, &frameWords[uploadNext], words);
            maxWords -= words;
        }
        uploadNext += words;
        if (uploadNext == end)
        {
            uploadRun++;
            uploadNext = uploadRun < uploadRunCount ? uploadRuns[uploadRun].start : 0;
        }
    }
    if (uploadRun == uploadRunCount && uploadSwaps && displayDriver->isDisplayListWriteDone())
    {
        uploadSwaps = false;
        displayDriver->swapDisplayList();
        swapInFlight = true;
        swapPolledAt = timer->millis();
        backList ^= 1;
    }
}

void cDisplay::setControlPosition(hControl handle, int16_t x, int16_t y)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    if (x >= 0)
        controlsTable[handle]->posX = x;
    if (y >= 0)
        controlsTable[handle]->posY = y;
}

void cDisplay::setControlSize(hControl handle, int16_t w, int16_t h)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    if (w >= 0)
        controlsTable[handle]->width = w;
    if (h >= 0)
        controlsTable[handle]->height = h;
}

void cDisplay::setControlStyle(hControl handle, uint32_t style)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;
    // sprawdzenie porpawnosci czcionki
    if (((style >> 8) & 15) > displayFontCount)
    {
        style &= ~(15 << 8);
    }

    // controlsTable[handle]->cStyle = style;
    controlsTable[handle]->setStyle(style);
}

void cDisplay::setControlStyle2(hControl handle, uint32_t style)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;
    // sprawdzenie porpawnosci czcionki
    if (((style >> 8) & 15) > displayFontCount)
    {
        style &= ~(15 << 8);
    }

    // controlsTable[handle]->cStyle = style;
    ((cLabel*)controlsTable[handle])->setStyle2(style);
}

void cDisplay::setControlShow(hControl handle)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    controlsTable[handle]->style |= (controlStyleShow);

    // uint32_t temp_style = controlsTable[handle]->style;
    // temp_style &= ~(controlStyleShow);
    // controlsTable[handle]->setStyle(style);
}

void cDisplay::setControlHide(hControl handle)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    controlsTable[handle]->style &= ~(controlStyleShow);
}

void cDisplay::setAddControlStyle(hControl handle, uint32_t style)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    uint32_t temp_style = controlsTable[handle]->style;
    temp_style |= (style);
    controlsTable[handle]->setStyle(temp_style);
}

void cDisplay::setRemoveControlStyle(hControl handle, uint32_t style)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    uint32_t temp_style = controlsTable[handle]->style;
    temp_style &= ~(style);
    controlsTable[handle]->setStyle(temp_style);
}

void cDisplay::setControlText(hControl handle, const char* text)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;
    controlsTable[handle]->setText(text);
}

void cDisplay::setControlText2(hControl handle, const char* text)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;
    ((cLabel*)controlsTable[handle])->setText2(text);
}

void cDisplay::setControlValue(hControl handle, int value)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;
    controlsTable[handle]->setValue(value);
}

void cDisplay::setControlColors(hControl handle, const uint32_t colorsTable[])
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;
    for (uint8_t i = 0; i < controlsTable[handle]->colorsCount; i++)
        if (colorsTable + i == NULL || colorsTable[i] > 0xFFFFFF)
            return;

    controlsTable[handle]->setColors(colorsTable);
}

void cDisplay::setControlData(hControl handle, void* data)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;
    controlsTable[handle]->setData(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cDisplay::setModulesControlDestroyPoint()
{
    int8_t found = -1;

    for (uint8_t i = 0; i < controlsCount; i++)
    {
        found = i; // punkt jako nastepna kontrolka w tablicy
        if (controlsTable[i] == NULL)
            break;
    }

    destroyPoint = found;
}

void cDisplay::destroyModulesControls()
{
    if (destroyPoint < 0 || destroyPoint >= controlsCount)
        return;

    for (uint8_t i = destroyPoint; i < controlsCount; i++)
    {
        forgetControl(controlsTable[i]);
        releaseFragment(controlsTable[i]);
        delete controlsTable[i];
        controlsTable[i] = NULL;
    }
}

void cDisplay::freeControlResources(int8_t controlsTableIndex)
{
    if (controlsTableIndex < 0 || controlsTableIndex > controlsCount - 1)
        return;

    // The controls above this one move down a place.
    forgetControl(controlsTable[controlsTableIndex]);
    releaseFragment(controlsTable[controlsTableIndex]);
    delete controlsTable[controlsTableIndex]->tiles;
    delete controlsTable[controlsTableIndex];
    controlsTable[controlsTableIndex] = NULL;

    // przesun wszystkie wskazniki w tablicy powyzej kasowanego
    for (int8_t i = controlsTableIndex; i < controlsCount - 1; i++)
    {
        controlsTable[i] = controlsTable[i + 1];
    }

    controlsTable[controlsCount - 1] = NULL; // ostatnia pozycja tablicy moze byc zerowana
}
int8_t cDisplay::takeFragment()
{
    return fragments.take();
}

void cDisplay::releaseFragment(cDisplayControl* control)
{
    if (control != NULL)
    {
        fragments.release(control->fragment);
    }
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cDisplay::destroyControl(hControl handle)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    freeControlResources(handle);
}

void cDisplay::refreshControl(hControl handle)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    // dorzuc kontrolke do kolejki fifo odtwarzania
    // jesli juz jest w kolejce to nic nie rob
    // jesli aktualnie odswiezana - zresetuj proces odswiezania

    // przeszukaj kolejke
    uint8_t i = refreshQueueBott;
    //
    if (refreshQueue[i] == handle)
    {
        if (refreshQueueTop != i)
        {
            i++;
            if (i >= controlsRefreshQueueSize)
                i = 0;
        }
    }
    // przeszukaj reszte kolejki
    while (i != refreshQueueTop) // ryzykowne ale optymalne
    {
        if (handle == refreshQueue[i])
        {
            return; // znaleziono w kolejce - wyjdz
        }
        i++;
        if (i >= controlsRefreshQueueSize)
            i = 0;
    }

    // dodaj kontorlke do kolejki
    refreshQueue[refreshQueueTop] = handle;
    refreshQueueTop++;
    if (refreshQueueTop >= controlsRefreshQueueSize)
    {
        refreshQueueTop = 0;
    }
}

// All queued controls are built before a frame is composed, so there is no
// partial state for callers to hold back any more.
void cDisplay::synchronizeRefresh() {}

void cDisplay::setClearRefreshFlag(hControl handle)
{
    if (handle < 0 || handle >= controlsCount || controlsTable[handle] == NULL)
        return;

    controlsTable[handle]->refresh = 0;
}

void cDisplay::resetControlQueue()
{
    refreshQueueTop = 0;
    refreshQueueBott = 0;
    frameBuilding = false;
}

uint8_t cDisplay::isIdle()
{
    return isControlsRefreshProcessIdle();
}

void cDisplay::forceAppedStage()
{
    composePending = true;
}

// Puts everything that is waiting on screen before returning, for callers
// that are about to keep the main loop busy for a while.
void cDisplay::processDisplayUpdateImmediate()
{
    TimeHold hold(timer);
    displayBench::Timed timed(displayBench::kDisplay);
    if (!state || isControlsRefreshProcessIdle())
    {
        return;
    }
    while (uploadSwaps)
    {
        continueUpload(kFrameWords);
    }
    if (!frameBuilding && refreshQueueTop == refreshQueueBott && !composePending)
    {
        return;
    }
    waitForChip();
    renderFrame(UINT32_MAX, kFrameWords);
    while (uploadSwaps)
    {
        continueUpload(kFrameWords);
    }
}

bool cDisplay::isControlsRefreshProcessIdle()
{
    return refreshQueueTop == refreshQueueBott && !composePending && !frameBuilding &&
           !uploadSwaps;
}
//=====================================================================================================
// jpg/png
//=====================================================================================================
uint8_t cDisplay::readImgFromSd(char* path, uint32_t address, int16_t max_w, int16_t max_h)
{
    FileSystem* fileSystem = TrackerImpl::getInstance()->getPlatform()->getFileSystem();

    strcat(path, ".jpg");

    if (!fileSystem->exists(path))
    {
        path[strlen(path) - 3] = 0;
        strcat(path, "jpeg");

        if (!fileSystem->exists(path))
        {
            return 1;
            // path[strlen(path)-4] = 0;
            // strcat(path,"png");
            // if(!SD.exists(path))
            //{
            //	return;
            //}
        }
    }

    if (img.status == 1 || img.status == 2)
    {
        return 1;
    }

    FileSystem::OpenResult isOpenResult = fileSystem->openFile(path, FileSystem ::kRead, &imgFile);
    bool isOpen = isOpenResult.isOpen;

    if (!isOpen)
    {
        return 1;
    }

    int32_t readBytes = 0;
    uint8_t currentBuffer[5000];
    readBytes = fileSystem->readFile(currentBuffer, 5000, imgFile);

    if (readBytes < 0)
    {
        fileSystem->closeFile(imgFile, false);
        return 1;
    }

    uint16_t width = 0;
    uint16_t height = 0;

    if (get_jpeg_size(currentBuffer, readBytes, &width, &height) == 0)
    {
        fileSystem->closeFile(imgFile, false);
        return 1;
    }

    if (width == 0 || width > max_w || height == 0 || height > max_h)
    {
        fileSystem->closeFile(imgFile, false);
        return 1;
    }

    img.size = fileSystem->getFileSize(imgFile);
    img.address = address;

    if (img.size > 1000000 - address)
    {
        fileSystem->closeFile(imgFile, false);
        return 1;
    }

    fileSystem->seekFile(0, imgFile);

    img.type = 0;
    img.loadProgress = 0;
    img.progressMax = img.size / imgBufforSize;
    img.status = 1;

    loadImage = 1;

    return 0;
}

void cDisplay::readImgFromMemory(uint8_t* data, uint32_t size) // todo
{
    loadImage = 1;

    img.type = 0;
    img.loadProgress = 0;
    img.data = data;
    img.size = size;
    img.progressMax = img.size / imgBufforSize;
    img.status = 1;
}

//=====================================================================================================
// grupowe
//=====================================================================================================
void cDisplay::hideAllControls()
{
    for (uint8_t i = 0; i < controlsCount; i++)
    {
        if (controlsTable[i] != NULL)
        {
            controlsTable[i]->style &= ~(controlStyleShow);
        }
    }
}

void cDisplay::clear()
{
    if (screen != NULL)
    {
        beginDirectScreen();
        showDirectScreen();
        return;
    }
    beginScreen();

    API_CLEAR_COLOR(0x000000);
    API_CLEAR(1, 1, 1);

    showScreen();
}
//=====================================================================================================
// debug
//=====================================================================================================

void cDisplay::printActualControlTableContent()
{
    LOG("");
    LOG("-----------------------------------------------------------");
    LOGF("%s", "   CONTROLS TABLE");
    LOGF("%s", "       DP: ");
    LOGF("%d\n", destroyPoint);
    LOG("-----------------------------------------------------------");
    LOG("      id                 show  style     ram size    refresh");

    char idString[20];
    char logString[100];

    for (uint8_t i = 0; i < controlsCount; i++)
    {
        if (controlsTable[i] == NULL)
        {
            LOG("");
            continue;
        }

        controlIdToString(controlsTable[i]->id, idString);

        sprintf(logString,
                " %-3u| %-17s| %-4u| %-8u| %-10u| %-5u|",
                i,
                idString,
                (unsigned int)controlsTable[i]->style & 1,
                (unsigned int)controlsTable[i]->style,
                (unsigned int)controlsTable[i]->ramSize,
                (unsigned int)controlsTable[i]->refresh);

        LOG(logString);
    }

    LOG("");
}

void cDisplay::controlIdToString(uint8_t id, char* string)
{
    switch (id)
    {
        case controlIdBar: strcpy(string, "bar"); break;
        case controlIdBgLabel: strcpy(string, "bgLabel"); break;
        case controlIdFrame: strcpy(string, "frame"); break;
        case controlIdEdit: strcpy(string, "edit"); break;
        case controlIdImg: strcpy(string, "img"); break;
        case controlIdLabel: strcpy(string, "label"); break;
        case controlIdHorizontalBar: strcpy(string, "horizontalBar"); break;
        case controlIdLineIndicator: strcpy(string, "lineIndicator"); break;
        case controlIdList: strcpy(string, "list"); break;
        case controlIdKeyboard: strcpy(string, "keyboard"); break;
        case controlIdNotePopup: strcpy(string, "notePopup"); break;
        case controlIdMultiLabel: strcpy(string, "multiLabel"); break;
        case controlIdParamValueList: strcpy(string, "paramValueList"); break;
        case controlIdPoints: strcpy(string, "waveformPoints"); break;
        case controlIdProcessingPopup: strcpy(string, "processingPopup"); break;
        case controlIdProgressCursor: strcpy(string, "progressCoursor"); break;
        case controlIdSimpleText: strcpy(string, "simpleText"); break;
        case controlIdSlicePoints: strcpy(string, "slicePoints"); break;
        case controlIdSongPlayer: strcpy(string, "player"); break;
        case controlIdSpectrum: strcpy(string, "waveform"); break;
        case controlIdStartScreen: strcpy(string, "startScreen"); break;
        case controlIdTemplate: strcpy(string, "template"); break;
        case controlIdTextBox: strcpy(string, "textBox"); break;
        case controlIdTextPopup: strcpy(string, "textPopup"); break;
        case controlIdTracker: strcpy(string, "tracker"); break;
        case controlIdWtProgress: strcpy(string, "progress"); break;
        case controlIdNotesKeyboardLabel: strcpy(string, "notesKeyboard"); break;
        default: strcpy(string, "undefined"); break;
    }
}

//=====================================================================================================
// hardware
//=====================================================================================================
void cDisplay::setBacklightBrightness(uint8_t value)
{
    //
    backlightBrightness = value;
    updateDisplaySettings = 1;
}

void cDisplay::setRotate(uint8_t value)
{
    //
    rotateValue = value;
    updateDisplaySettings = 1;
}

void cDisplay::turnOn()
{
    displayDriver->setPowerState(true);
}

void cDisplay::turnOff()
{
    displayDriver->setPowerState(false);
}

void cDisplay::setTheme(uint8_t index)
{
    switch (index)
    {
        case 0: theme = &themeDefault; break;
        case 1: theme = &themeWhiteout; break;
        case 2: theme = &themeAnniversary; break;
        default: theme = &themeDefault; break;
    }
}

void cDisplay::setCustomTheme(const Theme& customTheme)
{
    themeCustom = customTheme;
    theme = &themeCustom;
}

#pragma pack(push, 1)
struct PtFontHeader
{
    char magic[4];       // "PTFN"
    uint16_t version;    // 1
    uint16_t fontCount;  // 5
    uint8_t reserved[8];
};

struct PtFontEntry
{
    uint32_t offset;
    uint32_t size;
    uint16_t handle;
    uint16_t format;
};
#pragma pack(pop)

bool cDisplay::loadCustomFontFromSD(FileSystem* fs, const char* fontFilePath)
{
    if (!fs || !fontFilePath)
        return false;

    FileSystem::OpenResult isOpenResult = SdTextFile::openWithFallback(fs, fontFilePath, FileSystem::kRead);
    bool isOpen = isOpenResult.isOpen;
    FileSystem::FileHandle file = isOpenResult.handle;
    if (!isOpen || !file)
        return false;

    PtFontHeader header;
    if (fs->readFile(&header, sizeof(header), file) != static_cast<int32_t>(sizeof(header)))
    {
        fs->closeFile(file);
        return false;
    }

    header.version = littleEndian16(header.version);
    header.fontCount = littleEndian16(header.fontCount);
    if (memcmp(header.magic, "PTFN", 4) != 0 || header.version != 1 || header.fontCount != displayFontCount)
    {
        fs->closeFile(file);
        return false;
    }

    PtFontEntry entries[displayFontCount];
    if (fs->readFile(entries, sizeof(entries), file) != static_cast<int32_t>(sizeof(entries)))
    {
        fs->closeFile(file);
        return false;
    }

    for (uint8_t i = 0; i < displayFontCount; i++)
    {
        entries[i].offset = littleEndian32(entries[i].offset);
        entries[i].size = littleEndian32(entries[i].size);
        entries[i].handle = littleEndian16(entries[i].handle);
        entries[i].format = littleEndian16(entries[i].format);
    }

    for (uint8_t i = 0; i < displayFontCount; i++)
    {
        if (entries[i].size < 148 || entries[i].size > kMaxFontBufferSize)
        {
            fs->closeFile(file);
            return false;
        }
        if (entries[i].size < sizeof(fonts[i].data))
        {
            memset(decompressedFontsCommonBuffer, 0, sizeof(fonts[i].data));
        }

        fs->seekFile(entries[i].offset, file);
        if (fs->readFile(decompressedFontsCommonBuffer, entries[i].size, file) !=
            static_cast<int32_t>(entries[i].size))
        {
            fs->closeFile(file);
            return false;
        }

        uint16_t char_num = 0;
        for (int cha = 0; cha < 128; cha++)
        {
            if (decompressedFontsCommonBuffer[cha])
            {
                char_num++;
            }
        }

        memcpy(fonts[i].data, decompressedFontsCommonBuffer, sizeof(fonts[i].data));
        fonts[i].format = decompressedFontsCommonBuffer[128];
        fonts[i].linestride = decompressedFontsCommonBuffer[132];
        fonts[i].width = decompressedFontsCommonBuffer[136];
        fonts[i].height = decompressedFontsCommonBuffer[140];

        fonts[i].size = char_num * fonts[i].linestride * fonts[i].height + 148;
        fonts[i].handle = i + 1;

        fonts[i].address = (i == 0 ? 0 : fonts[i - 1].address + fonts[i - 1].size);
        int rest = fonts[i].address % 4;
        if (rest != 0)
        {
            fonts[i].address = fonts[i].address + (4 - rest);
        }

        fonts[i].source = fonts[i].address + 148;

        displayDriver->writeFontRAMG(decompressedFontsCommonBuffer, fonts[i].size, fonts[i].address);
    }

    fs->closeFile(file);

    bindFonts();

    return true;
}

void cDisplay::setFont(uint8_t index)
{
    (void)index;
    loadFont(fontsData1, displayFontCount);
}

uint8_t* cDisplay::decompressFont(const CompressedFontData* compressedFontData)
{
    decompress(compressedFontData->data, compressedFontData->count, decompressedFontsCommonBuffer);

    return decompressedFontsCommonBuffer;
}
