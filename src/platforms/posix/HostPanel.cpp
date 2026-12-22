#include "yiphopLog.h"
#include "HostPanel.h"
#include "HostKeyMap.h"

#include "DisplayList.h"
#include "Ft812Renderer.h"
#include "FT81x.h"
#include "HostPlatform.h"
#include "core/interfaceDefs.h"

#include <stdio.h>
#include <string.h>

// Written by tools/buildinfo.sh at every link: "branch@commit", "+" when modified.
extern "C" const char yiphopGitInfo[];

namespace
{
const int kFrameWidth = Ft812Renderer::kWidth + HostPanel::kExtraCols;
const int kFrameHeight = Ft812Renderer::kHeight + HostPanel::kExtraRows;

// Fonts the firmware binds to handles 1-5: Light 14, Light 17, Regular 14,
// Bold 17, Regular 12.
const int kFontKey = 3;
const int kFontName = 5;
const int kFontBig = 4;

const uint32_t kBackground = 0x161616;
const uint32_t kBezel = 0x0A0A0A;
const uint32_t kButton = 0x2A2A2A;
const uint32_t kDown = 0x2FBF4F;
const uint32_t kName = 0xF0F0F0;
const uint32_t kKey = 0xE8C84A;
const uint32_t kDark = 0x141414;
const uint32_t kHint = 0x8A8A8A;

// Geometry, in frame pixels.
const int kScreenButtonY = 494, kScreenButtonH = 78;
const int kPadX = 8, kPadY = 588, kPadPitchX = 66, kPadPitchY = 64, kPadW = 58, kPadH = 56;
const int kGridX = 832, kGridPitch = 88, kGridSize = 80;
const int kModeY[3] = { 12, 100, 188 };
const int kNavY[2] = { 406, 494 };
const int kEncoderX = 1045, kEncoderY = 742, kEncoderR = 105;

struct Control
{
    int button;
    const char* name;  // '\n' splits two lines
    bool arrow;        // name drawn in the middle (keys: HostKeyMap)
    const char* shift; // what it does with Shift, if printed on the Tracker
    uint32_t color;    // 0: plain
};

const Control kMode[3][5] = {
    { { interfaceButtonParams, "Instrument\nParameters", false, NULL, 0 },
      { interfaceButtonPerformance, "Perform", false, NULL, 0 },
      { interfaceButtonFile, "File", false, NULL, 0 },
      { interfaceButtonConfig, "Config", false, NULL, 0 },
      { interfaceButtonMaster, "Master", false, NULL, 0 } },
    { { interfaceButtonSampleLoad, "Sample\nLoader", false, NULL, 0 },
      { interfaceButtonSamplePlay, "Sample\nPlayback", false, NULL, 0 },
      { interfaceButtonSampleEdit, "Sample\nEditor", false, NULL, 0 },
      { interfaceButtonSampleRec, "Sample\nRecorder", false, NULL, 0 },
      { interfaceButtonSong, "Song", false, NULL, 0 } },
    { { interfaceButtonNote, "Note", false, NULL, 0x5FD6C4 },
      { interfaceButtonInstr, "Instrument", false, NULL, 0xE2DE9C },
      { interfaceButtonFx1, "FX1", false, NULL, 0xC383DA },
      { interfaceButtonFx2, "FX2", false, NULL, 0x52C6D8 },
      { interfaceButtonPattern, "Pattern", false, NULL, 0 } },
};

const Control kNav[2][5] = {
    { { interfaceButtonPlay, "Play", false, NULL, 0 },
      { interfaceButtonCopy, "Copy", false, "Paste", 0 },
      { interfaceButtonInsert, "Insert", false, "Home", 0 },
      { interfaceButtonUp, "Up", true, NULL, 0 },
      { interfaceButtonDelete, "Delete", false, "Backspace", 0 } },
    { { interfaceButtonRec, "Rec", false, NULL, 0xD7705F },
      { interfaceButtonShift, "Shift", false, NULL, 0 },
      { interfaceButtonLeft, "Left", true, NULL, 0 },
      { interfaceButtonDown, "Down", true, NULL, 0 },
      { interfaceButtonRight, "Right", true, NULL, 0 } },
};


bool inside(int x, int y, int x0, int y0, int w, int h)
{
    return x >= x0 && x < x0 + w && y >= y0 && y < y0 + h;
}

void color(uint32_t rgb)
{
    displayList::put(COLOR_RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255));
}

void rect(int x0, int y0, int x1, int y1, int radius)
{
    displayList::put(LINE_WIDTH(radius * 16));
    displayList::put(BEGIN(RECTS));
    displayList::put(VERTEX2F(x0 + radius, y0 + radius));
    displayList::put(VERTEX2F(x1 - radius, y1 - radius));
    displayList::put(END());
}

void circle(int x, int y, int r)
{
    displayList::put(POINT_SIZE(r * 16));
    displayList::put(BEGIN(FTPOINTS));
    displayList::put(VERTEX2F(x, y));
    displayList::put(END());
}

void text(int x, int y, int font, const char* s, uint32_t options)
{
    displayList::text((int16_t)x, (int16_t)y, (int16_t)font, (uint16_t)options, s, (uint32_t)strlen(s));
}

const HostKeyMap* keyMap = 0;

// The key that works target, as the panel prints it.
std::string keyLabel(int target)
{
    return keyMap != 0 ? keyMap->label(target) : std::string();
}

// A Tracker-style button: name at the bottom left, the key at the top left,
// the Shift function at the top right.
void drawControl(const Control& c, int x, int y, int w, int h, bool down)
{
    std::string key = keyLabel(c.button);
    uint32_t fill = down ? kDown : (c.color != 0 ? c.color : kButton);
    color(fill);
    rect(x, y, x + w - 1, y + h - 1, 5);
    bool light = down || c.color != 0;
    const char* nl = strchr(c.name, '\n');
    color(light ? kDark : kName);
    if (c.arrow)
    {
        // arrows: just the name, in the middle
        text(x + w / 2, y + h / 2, kFontBig, c.name, OPT_CENTER);
    }
    else if (nl != NULL)
    {
        char first[24];
        int n = (int)(nl - c.name);
        if (n > (int)sizeof(first) - 1)
            n = (int)sizeof(first) - 1;
        memcpy(first, c.name, n);
        first[n] = 0;
        text(x + 6, y + h - 24, kFontName, first, OPT_CENTERY);
        text(x + 6, y + h - 11, kFontName, nl + 1, OPT_CENTERY);
    }
    else
    {
        text(x + 6, y + h - 11, kFontName, c.name, OPT_CENTERY);
    }
    if (!key.empty())
    {
        color(light ? kDark : kKey);
        text(x + 6, y + 12, kFontKey, key.c_str(), OPT_CENTERY);
    }
    if (c.shift != NULL)
    {
        color(light ? kDark : kName);
        text(x + w - 6, y + 30, kFontName, c.shift, OPT_CENTERY | OPT_RIGHTX);
    }
}
} // namespace

HostPanel::Target HostPanel::hitTest(int x, int y)
{
    Target t;
    t.kind = kHitNothing;
    t.index = 0;
    for (int i = 0; i < 8; i++)
    {
        // the screen buttons, and the bar of labels above them on the screen
        if (inside(x, y, i * 100 + 10, kScreenButtonY, 80, kScreenButtonH) ||
            inside(x, y, i * 100, 424, 100, 56))
        {
            t.kind = kHitButton;
            t.index = interfaceButton0 + i;
            return t;
        }
    }
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 12; col++)
            if (inside(x, y, kPadX + col * kPadPitchX, kPadY + row * kPadPitchY, kPadW, kPadH))
            {
                t.kind = kHitPad;
                t.index = row * 12 + col;
                return t;
            }
    for (int col = 0; col < 5; col++)
    {
        int cx = kGridX + col * kGridPitch;
        for (int row = 0; row < 3; row++)
            if (inside(x, y, cx, kModeY[row], kGridSize, kGridSize))
            {
                t.kind = kHitButton;
                t.index = kMode[row][col].button;
                return t;
            }
        for (int row = 0; row < 2; row++)
            if (inside(x, y, cx, kNavY[row], kGridSize, kGridSize))
            {
                t.kind = kHitButton;
                t.index = kNav[row][col].button;
                return t;
            }
    }
    int dx = x - kEncoderX, dy = y - kEncoderY;
    if (dx * dx + dy * dy <= kEncoderR * kEncoderR)
    {
        t.kind = kHitEncoder;
        t.index = dx < 0 ? -1 : 1;
    }
    return t;
}

HostPanel::HostPanel(HostPlatform& platform_)
    : drawnCount(0),
      drawnX0(0),
      drawnY0(0),
      drawnX1(0),
      drawnY1(0),
      platform(platform_),
      drawnLedChanges((uint32_t)-1),
      drawnSwitchState((uint32_t)-1),
      drawnOnce(false),
      dirtyCount(0)
{
    memset(drawnButton, 0, sizeof(drawnButton));
    memset(drawnPad, 0, sizeof(drawnPad));
    memset(drawnLevel, 0, sizeof(drawnLevel));
}

// Adds a control's box. Past kMaxBoxes it joins the box that grows least.
void HostPanel::addDirty(int x, int y, int w, int h)
{
    Box b = { x, y, x + w, y + h };
    if (dirtyCount < kMaxBoxes)
    {
        dirty[dirtyCount++] = b;
        return;
    }
    int best = 0;
    long bestGrowth = -1;
    for (int i = 0; i < dirtyCount; i++)
    {
        const Box& d = dirty[i];
        int x0 = d.x0 < b.x0 ? d.x0 : b.x0, y0 = d.y0 < b.y0 ? d.y0 : b.y0;
        int x1 = d.x1 > b.x1 ? d.x1 : b.x1, y1 = d.y1 > b.y1 ? d.y1 : b.y1;
        long growth = (long)(x1 - x0) * (y1 - y0) - (long)(d.x1 - d.x0) * (d.y1 - d.y0);
        if (bestGrowth < 0 || growth < bestGrowth)
        {
            best = i;
            bestGrowth = growth;
        }
    }
    Box& d = dirty[best];
    if (b.x0 < d.x0) d.x0 = b.x0;
    if (b.y0 < d.y0) d.y0 = b.y0;
    if (b.x1 > d.x1) d.x1 = b.x1;
    if (b.y1 > d.y1) d.y1 = b.y1;
}

// Marks the controls whose look changed since the last draw and records
// their new state. False when nothing changed.
bool HostPanel::findDirty()
{
    HostSwitchGroup& buttons = platform.getHostButtons();
    HostSwitchGroup& pads = platform.getHostPads();
    HostLeds& leds = platform.getHostLeds();
    dirtyCount = 0;
    for (int i = 0; i < 8; i++)
    {
        int b = interfaceButton0 + i;
        bool down = buttons.isButtonPressed(b);
        if (down != drawnButton[b])
            addDirty(i * 100 + 10, kScreenButtonY, 80, kScreenButtonH);
    }
    for (int pad = 0; pad < 48; pad++)
    {
        bool down = pads.isButtonPressed(pad);
        int level = leds.level(pad);
        if (down != drawnPad[pad] || level != drawnLevel[pad])
            addDirty(kPadX + (pad % 12) * kPadPitchX, kPadY + (pad / 12) * kPadPitchY, kPadW, kPadH);
        drawnPad[pad] = down;
        drawnLevel[pad] = level;
    }
    for (int col = 0; col < 5; col++)
    {
        int x = kGridX + col * kGridPitch;
        for (int row = 0; row < 3; row++)
        {
            int b = kMode[row][col].button;
            if (buttons.isButtonPressed(b) != drawnButton[b])
                addDirty(x, kModeY[row], kGridSize, kGridSize);
        }
        for (int row = 0; row < 2; row++)
        {
            int b = kNav[row][col].button;
            if (buttons.isButtonPressed(b) != drawnButton[b])
                addDirty(x, kNavY[row], kGridSize, kGridSize);
        }
    }
    for (int b = 0; b < 64; b++)
        drawnButton[b] = buttons.isButtonPressed(b);
    return dirtyCount > 0;
}

// A cheap fingerprint of which switches are down.
uint32_t HostPanel::switchState() const
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < HostSwitchGroup::kMaxSwitches; i++)
    {
        uint32_t v = (platform.getHostButtons().isButtonPressed(i) ? 1u : 0u) |
                     (platform.getHostPads().isButtonPressed(i) ? 2u : 0u);
        h = (h ^ v) * 16777619u;
    }
    return h;
}

bool HostPanel::changed() const
{
    return platform.getHostLeds().changes() != drawnLedChanges || switchState() != drawnSwitchState;
}

namespace
{
char debugText[96] = "";
}

void HostPanel::setKeyMap(const HostKeyMap* map)
{
    keyMap = map;
}

void HostPanel::setDebugText(const char* text)
{
    snprintf(debugText, sizeof(debugText), "%s", text != 0 ? text : "");
}

bool HostPanel::draw(Ft812Renderer& renderer)
{
    drawnLedChanges = platform.getHostLeds().changes();
    drawnSwitchState = switchState();

    // Not limited to the chip's 2048 words: the panel is drawn only here.
    static const uint32_t kWords = 8192;
    static uint32_t words[kWords];

    // The first draw paints everything; later ones only the changed
    // controls.
    bool full = !drawnOnce;
    bool anyDirty = findDirty();
    drawnOnce = true;
    if (!full && !anyDirty)
        return false;
    if (full)
    {
        Box all = { 0, 0, kFrameWidth, kFrameHeight };
        dirty[0] = all;
        dirtyCount = 1;
    }
    drawnCount = dirtyCount;
    drawnX0 = kFrameWidth; drawnY0 = kFrameHeight; drawnX1 = 0; drawnY1 = 0;
    for (int i = 0; i < dirtyCount; i++)
    {
        drawnBoxes[i] = dirty[i];
        if (dirty[i].x0 < drawnX0) drawnX0 = dirty[i].x0;
        if (dirty[i].y0 < drawnY0) drawnY0 = dirty[i].y0;
        if (dirty[i].x1 > drawnX1) drawnX1 = dirty[i].x1;
        if (dirty[i].y1 > drawnY1) drawnY1 = dirty[i].y1;
    }
    displayList::capture(words, kWords - 1);
    displayList::put(VERTEX_FORMAT(0));
    // Each box is drawn on its own, under its scissor, with only the
    // controls that reach into it: a lit pad redraws one pad, not the
    // box around every pad that changed.
    for (int i = 0; i < dirtyCount; i++)
    {
        currentBox = dirty[i];
        displayList::put(SCISSOR_XY(currentBox.x0, currentBox.y0));
        displayList::put(SCISSOR_SIZE(currentBox.x1 - currentBox.x0, currentBox.y1 - currentBox.y0));
        drawContents();
    }

    uint32_t count = displayList::finish();
    if (count == 0)
        yiphopLog("yiphop: key panel does not fit its display list\n");
    words[count++] = FT_DISPLAY();
    renderer.renderExtra(words, count);
    return true;
}

// Whether [x0, x1) x [y0, y1) reaches into the box being drawn.
bool HostPanel::inBox(int x0, int y0, int x1, int y1) const
{
    return x0 < currentBox.x1 && x1 > currentBox.x0 && y0 < currentBox.y1 && y1 > currentBox.y0;
}

void HostPanel::drawContents()
{
    HostSwitchGroup& buttons = platform.getHostButtons();
    HostSwitchGroup& pads = platform.getHostPads();
    HostLeds& leds = platform.getHostLeds();
    const int sw = Ft812Renderer::kWidth, sh = Ft812Renderer::kHeight;

    // The case around the screen: right of it, then below it. Square
    // boxes, covering x0..x1 and y0..y1 whole (a rounded rect leaves its
    // outer row and column empty, which showed as a black seam at
    // x 799-800 and y 480). The bezel touches the
    // screen's last column and row without drawing over them.
    color(kBackground);
    rect(sw, 0, kFrameWidth - 1, kFrameHeight - 1, 0);
    rect(0, sh, sw - 1, kFrameHeight - 1, 0);
    color(kBezel);
    rect(sw, 0, sw + 4, sh + 4, 0);
    rect(0, sh, sw + 4, sh + 4, 0);

    for (int i = 0; i < 8; i++)
    {
        int x = i * 100 + 10;
        if (!inBox(x, kScreenButtonY, x + 80, kScreenButtonY + kScreenButtonH))
            continue;
        bool down = buttons.isButtonPressed(interfaceButton0 + i);
        color(down ? kDown : kButton);
        rect(x, kScreenButtonY, x + 79, kScreenButtonY + kScreenButtonH - 1, 5);
        color(down ? kDark : kKey);
        text(x + 40, kScreenButtonY + kScreenButtonH / 2, kFontKey,
             keyLabel(interfaceButton0 + i).c_str(), OPT_CENTER);
    }

    for (int row = 0; row < 4; row++)
    {
        for (int col = 0; col < 12; col++)
        {
            int pad = row * 12 + col;
            int x = kPadX + col * kPadPitchX, y = kPadY + row * kPadPitchY;
            if (!inBox(x, y, x + kPadW, y + kPadH))
                continue;
            int level = leds.level(pad);
            uint32_t fill = 0x8C8C8C;
            if (level > 0)
            {
                int v = 170 + level * 3;
                if (v > 255)
                    v = 255;
                fill = ((uint32_t)v << 16) | ((uint32_t)v << 8) | (uint32_t)v;
            }
            // A pressed pad lights white, as on the Tracker.
            if (pads.isButtonPressed(pad))
                fill = 0xFFFFFF;
            color(fill);
            rect(x, y, x + kPadW - 1, y + kPadH - 1, 3);
            // A single character large, a key name ("Home") smaller.
            std::string key = keyLabel(HostKeyMap::kPad + pad);
            if (!key.empty())
            {
                color(kDark);
                text(x + kPadW / 2, y + kPadH / 2, key.size() == 1 ? kFontBig : kFontKey, key.c_str(),
                     OPT_CENTER);
            }
        }
    }

    for (int col = 0; col < 5; col++)
    {
        int x = kGridX + col * kGridPitch;
        for (int row = 0; row < 3; row++)
            if (inBox(x, kModeY[row], x + kGridSize, kModeY[row] + kGridSize))
                drawControl(kMode[row][col], x, kModeY[row], kGridSize, kGridSize,
                            buttons.isButtonPressed(kMode[row][col].button));
        for (int row = 0; row < 2; row++)
            if (inBox(x, kNavY[row], x + kGridSize, kNavY[row] + kGridSize))
                drawControl(kNav[row][col], x, kNavY[row], kGridSize, kGridSize,
                            buttons.isButtonPressed(kNav[row][col].button));
    }

    // The encoder.
    const int er = kEncoderR + 4;
    if (!inBox(kEncoderX - er, kEncoderY - er, kEncoderX + er + 1, kEncoderY + er + 1) &&
        !inBox(kGridX, 290, kFrameWidth, 390))
        return;
    color(0x050505);
    circle(kEncoderX, kEncoderY, kEncoderR + 4);
    color(0x262626);
    circle(kEncoderX, kEncoderY, kEncoderR);
    color(0x333333);
    circle(kEncoderX, kEncoderY, kEncoderR - 30);
    color(kKey);
    text(kEncoderX, kEncoderY - 10, kFontKey, "wheel", OPT_CENTER);
    std::string turn = keyLabel(HostKeyMap::kEncoderUp) + " / " + keyLabel(HostKeyMap::kEncoderDown);
    text(kEncoderX, kEncoderY + 10, kFontKey, turn.c_str(), OPT_CENTER);
    color(kHint);
    text(kEncoderX - 52, kEncoderY + 50, kFontBig, "-", OPT_CENTER);
    text(kEncoderX + 52, kEncoderY + 50, kFontBig, "+", OPT_CENTER);

    color(kHint);
    text(kGridX, 300, kFontName, "Paste, Home, Backspace: hold Shift", OPT_CENTERY);
    std::string quit = keyLabel(HostKeyMap::kQuit);
    for (size_t i = 0; i < quit.size(); i++)
        if (quit[i] == ' ')
            quit[i] = '+'; // "Ctrl+Q"
    quit = "Quit: " + (quit.empty() ? std::string("close the window") : quit);
    text(kGridX, 320, kFontName, quit.c_str(), OPT_CENTERY);
    // The build, so a screenshot says which one it shows.
    char build[96];
    snprintf(build, sizeof(build), "Build: %s", yiphopGitInfo);
    text(kGridX, 360, kFontName, build, OPT_CENTERY);
    if (debugText[0] != 0)
        text(kGridX, 380, kFontName, debugText, OPT_CENTERY);
}
