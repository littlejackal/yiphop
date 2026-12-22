#ifndef HOST_PANEL_H_
#define HOST_PANEL_H_

#include <inttypes.h>

class HostPlatform;
class Ft812Renderer;
class HostKeyMap;

// The desktop key panel around the Tracker screen, laid out like the
// Tracker's front: screen buttons and pads under the screen, mode and edit
// buttons and the encoder to its right. Each control is labelled with the
// key that works it, lights while held, and can be clicked; the pads show
// their LEDs. It is drawn as a display list with the Tracker's own fonts,
// into the frame space right of and below the screen.
class HostPanel
{
  public:
    static const int kExtraCols = 480;
    static const int kExtraRows = 400;

    // What a point of the frame is: a button, a pad, or the encoder.
    enum TargetKind
    {
        kHitNothing,
        kHitButton,
        kHitPad,
        kHitEncoder
    };
    struct Target
    {
        TargetKind kind;
        int index; // button or pad number; encoder: -1 (left half) or +1
    };
    static Target hitTest(int x, int y);

    explicit HostPanel(HostPlatform& platform);

    // True when something the panel shows changed since the last draw().
    bool changed() const;
    // Redraws what changed; returns false when nothing needed drawing.
    // drawnBoxes: the parts of the frame the last draw() touched, one per
    // changed control (merged when there are more than kMaxBoxes);
    // drawnX0 .. drawnY1 bound them all.
    bool draw(Ft812Renderer& renderer);
    static const int kMaxBoxes = 16;
    struct Box
    {
        int x0, y0, x1, y1; // [x0, x1) x [y0, y1)
    };
    Box drawnBoxes[kMaxBoxes];
    int drawnCount;
    // A line under the build, set by --uidbgtext (undocumented): lets an
    // agent driving yiphop say on screen what a run is for. 0 or "" = none.
    static void setDebugText(const char* text);
    // Where the key labels come from (kept, not copied); 0: no labels.
    static void setKeyMap(const HostKeyMap* map);
    int drawnX0, drawnY0, drawnX1, drawnY1;

  private:
    HostPlatform& platform;
    uint32_t drawnLedChanges;
    uint32_t drawnSwitchState;
    uint32_t switchState() const;

    // What each control showed when last drawn, so a redraw can be limited
    // to the controls that changed (a full redraw is ~80 ms on a Tezro).
    bool drawnOnce;
    bool drawnButton[64];
    bool drawnPad[48];
    int drawnLevel[48];
    Box dirty[kMaxBoxes];
    int dirtyCount;
    Box currentBox; // the box drawContents() is drawing
    bool inBox(int x0, int y0, int x1, int y1) const;
    void drawContents();
    void addDirty(int x, int y, int w, int h);
    bool findDirty();
};

#endif
