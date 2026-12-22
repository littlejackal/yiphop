#ifndef HOST_WINDOW_H_
#define HOST_WINDOW_H_

#include <inttypes.h>

// A window that shows the Tracker's 800x480 frame and reports input. The
// backends (SDL, X11) only open the window, copy the frame into it and
// translate their events into these.
struct HostInputEvent
{
    enum Type
    {
        kNone,
        kQuit,
        kKeyPress,
        kKeyRelease,
        kMouseDown,
        kMouseUp,
        kMouseMove,
        kWheel
    };

    // Keys the input mapping uses. Letters and digits are their lower-case
    // ASCII codes; the rest have codes above 127.
    enum Key
    {
        kKeyUnknown = 0,
        kKeyBackspace = 8,
        kKeyTab = 9,
        kKeyReturn = 13,
        kKeyEscape = 27,
        kKeySpace = 32,
        kKeyLeft = 128,
        kKeyRight,
        kKeyUp,
        kKeyDown,
        kKeyShift,
        kKeyControl,
        kKeyAlt,
        kKeyF1,
        kKeyF2,
        kKeyF3,
        kKeyF4,
        kKeyF5,
        kKeyF6,
        kKeyF7,
        kKeyF8,
        kKeyF9,
        kKeyF10,
        kKeyF11,
        kKeyF12,
        kKeyDelete,
        kKeyHome,
        kKeyEnd,
        kKeyPageUp,
        kKeyPageDown
    };

    Type type;
    int key;     // kKeyPress, kKeyRelease: Key or ASCII
    bool repeat; // kKeyPress: auto-repeat
    int x, y;    // mouse events: position in frame pixels
    int button;  // kMouseDown, kMouseUp: 1 left, 2 middle, 3 right
    int wheel;   // kWheel: steps, positive away from the user
};

// A rectangle of the frame, in frame pixels.
struct HostRect
{
    int x, y, w, h;
};

class HostFrameTarget
{
  public:
    virtual ~HostFrameTarget() {}
    // Draw into pixels from now on; false if it cannot.
    virtual bool attachFrame(uint32_t* pixels, int stride, int rows) = 0;
    // Stop drawing into the buffer; returns where the frame is now.
    virtual const uint32_t* detachFrame() = 0;
};

class HostWindow
{
  public:
    virtual ~HostWindow() {}

    // scale: whole-number magnification of the width x height frame.
    virtual bool open(const char* title, int width, int height, int scale) = 0;
    // pixels: the top left width x height of an image of 0x??RRGGBB values,
    // stride values per row. Only the rectangle x, y, w, h can have changed
    // since the last call; a backend may update just that.
    virtual void present(const uint32_t* pixels, int stride, int x, int y, int w, int h) = 0;
    // The same for all the rectangles of one frame, shown together: a
    // backend that waits for each present (a vertical refresh, a round trip
    // to the X server) waits once.
    virtual void presentRects(const uint32_t* pixels, int stride, const HostRect* rects, int count)
    {
        for (int i = 0; i < count; i++)
            present(pixels, stride, rects[i].x, rects[i].y, rects[i].w, rects[i].h);
    }
    // Returns false when no event is waiting.
    virtual bool poll(HostInputEvent& event) = 0;
    // After open: whether frames with red and blue exchanged (0x??BBGGRR,
    // Ft812Renderer::setSwapRedBlue) are what this window shows as a plain
    // copy. The caller then sets the renderer to match and calls
    // setFrameSwapped(true).
    virtual bool prefersSwappedFrames() const { return false; }
    virtual void setFrameSwapped(bool swapped) {}
    // A window whose image holds the frame's pixels as they are can lend
    // it to the frame's owner to draw into: then presenting only sends the
    // changed rectangles. The window attaches the target when it has such
    // an image, detaches it before the image goes (a resize) and on
    // setFrameTarget(0). Pixels later passed to present() are the image's.
    virtual void setFrameTarget(HostFrameTarget* target) {}
};

// The backends: HostBackends.h.

#endif
