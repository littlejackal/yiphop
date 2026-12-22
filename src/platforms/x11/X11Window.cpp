// Xlib window backend: IRIX, and the Mac through XQuartz. C++98 and plain
// Xlib (X11R6), with the MIT-SHM extension when the server is local.
//
// The frame is scaled by the largest whole factor that fits the window and
// centred, so pixels stay sharp. Any TrueColor or DirectColor visual of 15
// bits or more works; the conversion follows the visual's masks and the
// image's byte order, so a big-endian server (IRIX) needs nothing special.

#include "HostClock.h"
#include "X11Convert.h"
#include "yiphopLog.h"
#include "HostAudio.h"
#include "HostWindow.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/XShm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/time.h>

namespace
{
int translateKeysym(KeySym k)
{
    if (k >= XK_a && k <= XK_z)
        return (int)k; // same values as ASCII
    if (k >= XK_A && k <= XK_Z)
        return (int)(k - XK_A + 'a');
    if (k >= XK_0 && k <= XK_9)
        return (int)k;
    switch (k)
    {
        case XK_BackSpace: return HostInputEvent::kKeyBackspace;
        case XK_Tab: return HostInputEvent::kKeyTab;
        case XK_Return:
        case XK_KP_Enter: return HostInputEvent::kKeyReturn;
        case XK_Escape: return HostInputEvent::kKeyEscape;
        case XK_space: return HostInputEvent::kKeySpace;
        case XK_Left: return HostInputEvent::kKeyLeft;
        case XK_Right: return HostInputEvent::kKeyRight;
        case XK_Up: return HostInputEvent::kKeyUp;
        case XK_Down: return HostInputEvent::kKeyDown;
        case XK_Shift_L:
        case XK_Shift_R: return HostInputEvent::kKeyShift;
        case XK_Control_L:
        case XK_Control_R:
        case XK_Super_L: // Command under XQuartz
        case XK_Super_R: return HostInputEvent::kKeyControl;
        case XK_Alt_L:
        case XK_Alt_R:
        case XK_Meta_L:
        case XK_Meta_R:
        case XK_Mode_switch: // Option under XQuartz by default
            return HostInputEvent::kKeyAlt;
        case XK_F1: return HostInputEvent::kKeyF1;
        case XK_F2: return HostInputEvent::kKeyF2;
        case XK_F3: return HostInputEvent::kKeyF3;
        case XK_F4: return HostInputEvent::kKeyF4;
        case XK_F5: return HostInputEvent::kKeyF5;
        case XK_F6: return HostInputEvent::kKeyF6;
        case XK_F7: return HostInputEvent::kKeyF7;
        case XK_F8: return HostInputEvent::kKeyF8;
        case XK_F9: return HostInputEvent::kKeyF9;
        case XK_F10: return HostInputEvent::kKeyF10;
        case XK_F11: return HostInputEvent::kKeyF11;
        case XK_F12: return HostInputEvent::kKeyF12;
        case XK_Delete: return HostInputEvent::kKeyDelete;
        case XK_Home: return HostInputEvent::kKeyHome;
        case XK_End: return HostInputEvent::kKeyEnd;
        case XK_Prior: return HostInputEvent::kKeyPageUp;
        case XK_Next: return HostInputEvent::kKeyPageDown;
        default:
            if (k >= 0x20 && k < 0x7F)
                return (int)k; // Latin-1 punctuation keysyms are ASCII
            return HostInputEvent::kKeyUnknown;
    }
}

// Where an 8-bit channel goes in a pixel of the visual.
struct Channel
{
    int shift; // left shift of the 8-bit value's top bit to the mask's top bit
    unsigned long mask;
};

Channel channelFor(unsigned long mask)
{
    Channel c;
    c.mask = mask;
    int top = -1;
    for (int b = 0; b < (int)(8 * sizeof(unsigned long)); b++)
        if (mask & (1UL << b))
            top = b;
    c.shift = top - 7;
    return c;
}

unsigned long place(uint32_t v, const Channel& c)
{
    unsigned long p = c.shift >= 0 ? ((unsigned long)v << c.shift) : ((unsigned long)v >> -c.shift);
    return p & c.mask;
}

bool shmFailed = false;
int shmErrorHandler(Display*, XErrorEvent*)
{
    shmFailed = true;
    return 0;
}

class X11Window : public HostWindow
{
  public:
    X11Window()
        : display(NULL), window(0), gc(0), image(NULL), useShm(false), width(0), height(0), scale(1), offsetX(0),
          offsetY(0), winW(0), winH(0), needClear(true), lastPixels(NULL), lastStride(0), previous(NULL), hintX0(0), hintY0(0), hintX1(0), hintY1(0), timing(getenv("YIPHOP_TIMING") != NULL), frameSwapped(false), target(NULL), shared(false), draws(0), convertUs(0), putUs(0), pixelsSent(0)
    {
        memset(&shmInfo, 0, sizeof(shmInfo));
    }

    virtual ~X11Window()
    {
        destroyImage();
        free(previous);
        if (display != NULL)
        {
            if (gc)
                XFreeGC(display, gc);
            if (window)
                XDestroyWindow(display, window);
            XCloseDisplay(display);
        }
    }

    virtual bool open(const char* title, int w, int h, int initialScale)
    {
        display = XOpenDisplay(NULL);
        if (display == NULL)
        {
            yiphopLog("yiphop: cannot open X display %s\n", getenv("DISPLAY") ? getenv("DISPLAY") : "(DISPLAY unset)");
            return false;
        }
        int screen = DefaultScreen(display);
        if (!findVisual(screen))
        {
            yiphopLog("yiphop: no TrueColor visual of 15 bits or more on this display\n");
            return false;
        }
        width = w;
        height = h;
        scale = initialScale > 0 ? initialScale : 1;
        winW = w * scale;
        winH = h * scale;

        XSetWindowAttributes attrs;
        memset(&attrs, 0, sizeof(attrs));
        attrs.colormap = XCreateColormap(display, RootWindow(display, screen), visual.visual, AllocNone);
        attrs.background_pixel = 0;
        attrs.border_pixel = 0;
        attrs.event_mask = ExposureMask | StructureNotifyMask | KeyPressMask | KeyReleaseMask | ButtonPressMask |
                           ButtonReleaseMask | PointerMotionMask | FocusChangeMask;
        window = XCreateWindow(display, RootWindow(display, screen), 0, 0, winW, winH, 0, visual.depth, InputOutput,
                               visual.visual, CWColormap | CWBackPixel | CWBorderPixel | CWEventMask, &attrs);
        XStoreName(display, window, title);
        // A fixed size (--scale picks it): the window manager is asked not
        // to resize it. One that does anyway is still handled.
        XSizeHints* hints = XAllocSizeHints();
        hints->flags = PMinSize | PMaxSize;
        hints->min_width = hints->max_width = winW;
        hints->min_height = hints->max_height = winH;
        XSetWMNormalHints(display, window, hints);
        XFree(hints);
        wmDelete = XInternAtom(display, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(display, window, &wmDelete, 1);
        gc = XCreateGC(display, window, 0, NULL);

        int major, minor;
        Bool pixmaps;
        useShm = XShmQueryExtension(display) && XShmQueryVersion(display, &major, &minor, &pixmaps) &&
                 getenv("YIPHOP_NO_SHM") == NULL;
        XMapWindow(display, window);
        XFlush(display);
        return true;
    }

    virtual void present(const uint32_t* pixels, int stride, int x, int y, int w, int h)
    {
        lastPixels = pixels;
        lastStride = stride;
        hintX0 = x < 0 ? 0 : x;
        hintY0 = y < 0 ? 0 : y;
        hintX1 = x + w > width ? width : x + w;
        hintY1 = y + h > height ? height : y + h;
        draw();
        hintX0 = 0; hintY0 = 0; hintX1 = width; hintY1 = height;
    }

    // Puts each rectangle, then waits for the server once. The rectangles
    // do not overlap, so converting one does not touch pixels the server
    // may still be reading for another.
    virtual void presentRects(const uint32_t* pixels, int stride, const HostRect* rects, int count)
    {
        lastPixels = pixels;
        lastStride = stride;
        bool put = false;
        for (int i = 0; i < count; i++)
        {
            const HostRect& r = rects[i];
            hintX0 = r.x < 0 ? 0 : r.x;
            hintY0 = r.y < 0 ? 0 : r.y;
            hintX1 = r.x + r.w > width ? width : r.x + r.w;
            hintY1 = r.y + r.h > height ? height : r.y + r.h;
            if (hintX1 > hintX0 && hintY1 > hintY0)
                put = draw(false) || put;
        }
        hintX0 = 0; hintY0 = 0; hintX1 = width; hintY1 = height;
        if (put)
            XSync(display, False);
    }

    // An XBGR visual (the Tezro's): frames with red and blue swapped are
    // its pixels as they are.
    virtual bool prefersSwappedFrames() const
    {
        return isByteChannel(red) && isByteChannel(green) && isByteChannel(blue) && red.shift == 0 &&
               green.shift == 8 && blue.shift == 16;
    }
    virtual void setFrameSwapped(bool swapped) { frameSwapped = swapped; }

    virtual void setFrameTarget(HostFrameTarget* t)
    {
        detachTarget();
        target = t;
        attachTarget();
    }

    virtual bool poll(HostInputEvent& e)
    {
        while (XPending(display) > 0)
        {
            XEvent ev;
            XNextEvent(display, &ev);
            e.type = HostInputEvent::kNone;
            e.key = 0;
            e.repeat = false;
            e.x = e.y = 0;
            e.button = 0;
            e.wheel = 0;
            switch (ev.type)
            {
                case ClientMessage:
                    if ((Atom)ev.xclient.data.l[0] == wmDelete)
                    {
                        e.type = HostInputEvent::kQuit;
                        return true;
                    }
                    break;
                case ConfigureNotify:
                    if (ev.xconfigure.width != winW || ev.xconfigure.height != winH)
                    {
                        winW = ev.xconfigure.width;
                        winH = ev.xconfigure.height;
                        layout();
                    }
                    break;
                case Expose:
                    if (ev.xexpose.count == 0)
                    {
                        needClear = true;
                        draw();
                    }
                    break;
                case KeyPress:
                case KeyRelease:
                {
                    e.key = translateKeysym(XLookupKeysym(&ev.xkey, 0));
                    if (e.key == HostInputEvent::kKeyUnknown)
                        break;
                    if (ev.type == KeyRelease && isAutoRepeat(ev))
                    {
                        // X reports a held key as release + press pairs:
                        // drop the release, report the press as a repeat.
                        XEvent next;
                        XNextEvent(display, &next);
                        e.type = HostInputEvent::kKeyPress;
                        e.repeat = true;
                        return true;
                    }
                    e.type = ev.type == KeyPress ? HostInputEvent::kKeyPress : HostInputEvent::kKeyRelease;
                    return true;
                }
                case ButtonPress:
                case ButtonRelease:
                    if (ev.xbutton.button == Button4 || ev.xbutton.button == Button5)
                    {
                        if (ev.type == ButtonRelease)
                            break;
                        e.type = HostInputEvent::kWheel;
                        e.wheel = ev.xbutton.button == Button4 ? 1 : -1;
                        return true;
                    }
                    e.type = ev.type == ButtonPress ? HostInputEvent::kMouseDown : HostInputEvent::kMouseUp;
                    toFrame(ev.xbutton.x, ev.xbutton.y, e);
                    e.button = ev.xbutton.button == Button1 ? 1 : ev.xbutton.button == Button2 ? 2 : 3;
                    return true;
                case MotionNotify:
                    e.type = HostInputEvent::kMouseMove;
                    toFrame(ev.xmotion.x, ev.xmotion.y, e);
                    return true;
                default:
                    break;
            }
        }
        return false;
    }

  private:
    bool findVisual(int screen)
    {
        static const int depths[] = { 24, 32, 16, 15 };
        for (unsigned i = 0; i < sizeof(depths) / sizeof(depths[0]); i++)
        {
            if (XMatchVisualInfo(display, screen, depths[i], TrueColor, &visual) ||
                XMatchVisualInfo(display, screen, depths[i], DirectColor, &visual))
            {
                red = channelFor(visual.red_mask);
                green = channelFor(visual.green_mask);
                blue = channelFor(visual.blue_mask);
                return true;
            }
        }
        return false;
    }

    // A release is an auto-repeat when a press of the same key at the same
    // time is already queued behind it.
    bool isAutoRepeat(const XEvent& release)
    {
        if (XEventsQueued(display, QueuedAfterReading) == 0)
            return false;
        XEvent next;
        XPeekEvent(display, &next);
        return next.type == KeyPress && next.xkey.keycode == release.xkey.keycode &&
               next.xkey.time == release.xkey.time;
    }

    void toFrame(int wx, int wy, HostInputEvent& e)
    {
        e.x = (wx - offsetX) / scale;
        e.y = (wy - offsetY) / scale;
        if (wx < offsetX)
            e.x = -1;
        if (wy < offsetY)
            e.y = -1;
    }

    // The largest whole scale that fits the window, centred.
    void layout()
    {
        int s = winW / width;
        if (winH / height < s)
            s = winH / height;
        if (s < 1)
            s = 1;
        if (s != scale || image == NULL)
        {
            destroyImage();
            scale = s;
        }
        offsetX = (winW - width * scale) / 2;
        offsetY = (winH - height * scale) / 2;
        needClear = true;
        draw();
    }

    bool createImage()
    {
        int w = width * scale, h = height * scale;
        if (useShm)
        {
            image = XShmCreateImage(display, visual.visual, visual.depth, ZPixmap, NULL, &shmInfo, w, h);
            if (image != NULL)
            {
                shmInfo.shmid = shmget(IPC_PRIVATE, image->bytes_per_line * h, IPC_CREAT | 0600);
                if (shmInfo.shmid >= 0)
                {
                    shmInfo.shmaddr = image->data = (char*)shmat(shmInfo.shmid, NULL, 0);
                    shmInfo.readOnly = False;
                    // A remote server fails the attach: fall back to XPutImage.
                    shmFailed = false;
                    XErrorHandler old = XSetErrorHandler(shmErrorHandler);
                    XShmAttach(display, &shmInfo);
                    XSync(display, False);
                    XSetErrorHandler(old);
                    shmctl(shmInfo.shmid, IPC_RMID, NULL); // freed once both sides detach
                    if (!shmFailed && image->data != (char*)-1)
                        return true;
                    if (image->data != (char*)-1)
                        shmdt(shmInfo.shmaddr);
                }
                image->data = NULL;
                XDestroyImage(image);
                image = NULL;
            }
            useShm = false;
        }
        int pad = visual.depth > 16 ? 32 : 16;
        image = XCreateImage(display, visual.visual, visual.depth, ZPixmap, 0, NULL, w, h, pad, 0);
        if (image == NULL)
            return false;
        image->data = (char*)malloc(image->bytes_per_line * h);
        return image->data != NULL;
    }

    // Lends the image to the frame's owner when it holds the frame's
    // pixels and is the frame's size (YIPHOP_NO_SHARED_FRAME: never, for
    // comparisons; undocumented).
    void attachTarget()
    {
        if (target == NULL || shared || !imageIsFrame() || image->bytes_per_line != width * 4 ||
            getenv("YIPHOP_NO_SHARED_FRAME") != NULL)
            return;
        if (target->attachFrame((uint32_t*)image->data, width, height))
        {
            shared = true;
            lastPixels = (const uint32_t*)image->data;
            lastStride = width;
            yiphopLog("x11: drawing straight into the window's image");
        }
    }

    void detachTarget()
    {
        if (!shared)
            return;
        lastPixels = target->detachFrame();
        lastStride = width;
        shared = false;
    }

    void destroyImage()
    {
        detachTarget();
        if (image == NULL)
            return;
        if (useShm)
        {
            XShmDetach(display, &shmInfo);
            XSync(display, False);
            shmdt(shmInfo.shmaddr);
            image->data = NULL;
        }
        XDestroyImage(image); // frees malloc'd data too
        image = NULL;
    }

    // Whether the image's pixels are the frame's as they are (32 bits,
    // the same channel order and byte order, scale 1): then presenting is a
    // copy, and the image itself is the record of what the window shows.
    bool imageIsFrame() const
    {
        if (image == NULL || image->bits_per_pixel != 32 || scale != 1)
            return false;
        static const uint32_t kOne = 1;
        bool hostMsb = *(const unsigned char*)&kOne == 0;
        const Channel& r = frameSwapped ? blue : red;
        const Channel& b = frameSwapped ? red : blue;
        return (image->byte_order == MSBFirst) == hostMsb && isByteChannel(r) && isByteChannel(green) &&
               isByteChannel(b) && r.shift == 16 && green.shift == 8 && b.shift == 0;
    }

    // Converts frame pixels [x0, x1) x [y0, y1) into the image, scaled.
    void convert(int x0, int y0, int x1, int y1)
    {
        int bpp = image->bits_per_pixel;
        bool msb = image->byte_order == MSBFirst;
        int bytesPerPixel = bpp / 8;
        // The common case: 32 bits with 8-bit channels; one shift each.
        // A swapped frame has red where blue is: exchange the two channels.
        const Channel& red = frameSwapped ? this->blue : this->red;
        const Channel& blue = frameSwapped ? this->red : this->blue;
        bool fast32 = bpp == 32 && isByteChannel(red) && isByteChannel(green) && isByteChannel(blue);
        static const uint32_t kOne = 1;
        bool hostMsb = *(const unsigned char*)&kOne == 0;
        // The frame's pixels are the image's: copy (the top byte is padding
        // the visual does not use).
        bool copy = imageIsFrame();
        for (int y = y0; y < y1; y++)
        {
            const uint32_t* src = lastPixels + y * lastStride;
            unsigned char* row = (unsigned char*)image->data + (y * scale) * image->bytes_per_line;
            unsigned char* d = row + x0 * scale * bytesPerPixel;
            if (copy)
            {
                memcpy(d, src + x0, (size_t)(x1 - x0) * 4);
            }
            else if (fast32 && scale == 1)
            {
                x11ConvertRow32(src + x0, (uint32_t*)d, x1 - x0, red.shift, green.shift, blue.shift,
                                msb != hostMsb);
            }
            else if (fast32)
            {
                int rs = red.shift, gs = green.shift, bs = blue.shift;
                uint32_t* out = (uint32_t*)d;
                for (int x = x0; x < x1; x++)
                {
                    uint32_t p = src[x];
                    uint32_t v = (((p >> 16) & 255) << rs) | (((p >> 8) & 255) << gs) | ((p & 255) << bs);
                    if (msb != hostMsb)
                        v = (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24);
                    for (int r = 0; r < scale; r++)
                        *out++ = v;
                }
            }
            else
            {
                for (int x = x0; x < x1; x++)
                {
                    uint32_t p = src[x];
                    unsigned long v = place((p >> 16) & 255, red) | place((p >> 8) & 255, green) | place(p & 255, blue);
                    for (int r = 0; r < scale; r++)
                        d = putPixel(d, v, bpp, msb);
                }
            }
            size_t bytes = (size_t)(x1 - x0) * scale * bytesPerPixel;
            unsigned char* first = row + x0 * scale * bytesPerPixel;
            for (int r = 1; r < scale; r++)
                memcpy(first + r * image->bytes_per_line, first, bytes);
        }
    }

    // A channel whose mask is 8 bits, starting at a multiple of 8.
    static bool isByteChannel(const Channel& c)
    {
        return c.shift >= 0 && c.shift % 8 == 0 && c.shift <= 24 && c.mask == (0xFFUL << c.shift);
    }

    static unsigned char* putPixel(unsigned char* d, unsigned long v, int bpp, bool msb)
    {
        if (bpp == 32)
        {
            if (msb)
            {
                d[0] = (unsigned char)(v >> 24); d[1] = (unsigned char)(v >> 16);
                d[2] = (unsigned char)(v >> 8); d[3] = (unsigned char)v;
            }
            else
            {
                d[0] = (unsigned char)v; d[1] = (unsigned char)(v >> 8);
                d[2] = (unsigned char)(v >> 16); d[3] = (unsigned char)(v >> 24);
            }
            return d + 4;
        }
        if (bpp == 24)
        {
            if (msb)
            {
                d[0] = (unsigned char)(v >> 16); d[1] = (unsigned char)(v >> 8); d[2] = (unsigned char)v;
            }
            else
            {
                d[0] = (unsigned char)v; d[1] = (unsigned char)(v >> 8); d[2] = (unsigned char)(v >> 16);
            }
            return d + 3;
        }
        if (msb)
        {
            d[0] = (unsigned char)(v >> 8); d[1] = (unsigned char)v;
        }
        else
        {
            d[0] = (unsigned char)v; d[1] = (unsigned char)(v >> 8);
        }
        return d + 2;
    }

    // Sends only the part of the frame that changed since the last draw: on
    // IRIX converting and sending the whole 1280x880 frame took ~95 ms.
    // Returns whether an image was put. sync: wait for the server to take
    // it before returning (the image is written again after that).
    bool draw(bool sync = true)
    {
        if (lastPixels == NULL)
            return false;
        bool full = false;
        if (image == NULL)
        {
            offsetX = (winW - width * scale) / 2;
            offsetY = (winH - height * scale) / 2;
            if (!createImage())
                return false;
            full = true;
            attachTarget();
        }
        if (needClear)
        {
            XClearWindow(display, window);
            needClear = false;
            full = true;
        }
        // Where the image holds the frame's pixels, it is what the window
        // shows: compare with it and copy the changes straight in. Otherwise
        // keep a copy of the last frame sent.
        bool direct = imageIsFrame();
        // Drawn straight into the image: it holds the frame already, so
        // send what the caller says changed, with nothing to compare.
        bool inImage = shared && lastPixels == (const uint32_t*)image->data;
        if (direct)
        {
            free(previous);
            previous = NULL;
        }
        else if (previous == NULL)
        {
            previous = (uint32_t*)malloc((size_t)width * height * 4);
            full = true;
        }

        int x0 = 0, y0 = 0, x1 = width, y1 = height;
        if (hintX1 <= hintX0 || hintY1 <= hintY0)
        {
            hintX0 = 0; hintY0 = 0; hintX1 = width; hintY1 = height;
        }
        if (inImage)
        {
            if (!full)
            {
                x0 = hintX0; y0 = hintY0; x1 = hintX1; y1 = hintY1;
            }
        }
        else if (!full && (direct || previous != NULL))
        {
            // The changed rows, and the columns that changed within them,
            // looking only where the caller says something may have changed.
            x0 = width; x1 = 0; y0 = height; y1 = 0;
            for (int y = hintY0; y < hintY1; y++)
            {
                const uint32_t* a = lastPixels + y * lastStride;
                uint32_t* b = direct ? (uint32_t*)(image->data + y * image->bytes_per_line)
                                     : previous + y * width;
                int l = hintX0;
                while (l < hintX1 && a[l] == b[l])
                    l++;
                if (l == hintX1)
                    continue;
                int r = hintX1;
                while (r > l && a[r - 1] == b[r - 1])
                    r--;
                // Remember what is sent: only the span that changed (the
                // rest of the row is equal already).
                memcpy(b + l, a + l, (size_t)(r - l) * 4);
                if (l < x0) x0 = l;
                if (r > x1) x1 = r;
                if (y < y0) y0 = y;
                y1 = y + 1;
            }
            if (y1 <= y0)
                return false; // nothing changed
        }
        else if (direct)
        {
            // A full draw straight into the image.
            for (int y = y0; y < y1; y++)
                memcpy(image->data + y * image->bytes_per_line + x0 * 4, lastPixels + y * lastStride + x0,
                       (size_t)(x1 - x0) * 4);
        }
        else if (previous != NULL)
        {
            // A full draw: the scan above did not run, so copy it all.
            for (int y = y0; y < y1; y++)
                memcpy(previous + y * width + x0, lastPixels + y * lastStride + x0, (size_t)(x1 - x0) * 4);
        }

        uint64_t t0 = timing ? nowUs() : 0;
        if (!direct) // a direct draw has copied its changes already
            convert(x0, y0, x1, y1);
        uint64_t t1 = timing ? nowUs() : 0;
        int sx = x0 * scale, sy = y0 * scale, sw = (x1 - x0) * scale, sh = (y1 - y0) * scale;
        if (useShm)
            XShmPutImage(display, window, gc, image, sx, sy, offsetX + sx, offsetY + sy, sw, sh, False);
        else
            XPutImage(display, window, gc, image, sx, sy, offsetX + sx, offsetY + sy, sw, sh);
        // Wait for the server to take the image before it is written again.
        if (sync)
            XSync(display, False);
        if (timing)
        {
            uint64_t t2 = nowUs();
            convertUs += t1 - t0;
            putUs += t2 - t1;
            pixelsSent += (uint64_t)sw * sh;
            if (++draws == 25)
            {
                yiphopLog("x11: %d draws: convert %.1f ms, put+sync %.1f ms, %.0f kpixels per draw (%s, depth %d, %d bpp, scale %d)\n",
                        draws, convertUs / 1000.0 / draws, putUs / 1000.0 / draws, pixelsSent / 1000.0 / draws,
                        useShm ? "shm" : "no shm", visual.depth, image->bits_per_pixel, scale);
                draws = 0;
                convertUs = putUs = pixelsSent = 0;
            }
        }
        return true;
    }

    static uint64_t nowUs()
    {
        return hostClockUs();
    }

    Display* display;
    Window window;
    GC gc;
    Atom wmDelete;
    XVisualInfo visual;
    Channel red, green, blue;
    XImage* image;
    XShmSegmentInfo shmInfo;
    bool useShm;
    int width, height; // frame
    int scale, offsetX, offsetY;
    int winW, winH;
    bool needClear;
    const uint32_t* lastPixels;
    int lastStride;
    uint32_t* previous; // what the window shows, for finding changes
    int hintX0, hintY0, hintX1, hintY1; // where present() says to look
    bool timing;        // YIPHOP_TIMING: report convert and put times
    bool frameSwapped;  // frames come with red and blue exchanged
    HostFrameTarget* target; // the frame's owner, which can draw into the image
    bool shared;        // target is drawing into the image
    int draws;
    uint64_t convertUs, putUs, pixelsSent;
};
} // namespace

HostWindow* createX11Window()
{
    return new X11Window();
}
