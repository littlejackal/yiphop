#ifndef FT812_RENDERER_H_
#define FT812_RENDERER_H_

#include <inttypes.h>

#include "Canvas.h"

// A software stand-in for the FT812 graphics engine: it executes a display
// list (the words the firmware writes to RAM_DL) against the contents of
// RAM_G and produces the 800x480 frame the chip would show.
//
// Covered: points, lines, line strips, edge strips, rectangles and bitmaps
// (L1/L2/L4/L8, RGB565, ARGB1555/4/2, PALETTED8), colour and alpha, blending,
// alpha test, stencil, scissor, colour mask, bitmap transforms, saved
// contexts, CALL/JUMP/RETURN. Lines, points and rectangle corners are
// anti-aliased by coverage. Tags are ignored.
//
// Bitmap handle settings live outside the graphics context and persist from
// one display list to the next, as on the chip.
//
// It is also the host's Screen (M4): the display controls draw into the
// frame through the Canvas calls, which use the same rasteriser as the
// display lists, and cDisplay redraws only the boxes that changed.
class Ft812Renderer : public Screen
{
  public:
    static const int kWidth = 800;
    static const int kHeight = 480;
    static const uint32_t kDisplayListWords = 2048;

    // extraCols/extraRows: frame space right of and below the 800x480
    // screen for the host's own drawing (the desktop key panel). Lists drawn
    // with render() stay inside the screen; renderExtra() may draw anywhere.
    Ft812Renderer(const uint8_t* ramG, uint32_t ramGSize, int extraCols = 0, int extraRows = 0);
    ~Ft812Renderer();

    void render(const uint32_t* words, uint32_t count);
    void renderExtra(const uint32_t* words, uint32_t count);
    int frameWidth() const { return width; }
    int frameHeight() const { return height; }

    // Red and blue change places in the frame, so a window whose pixels
    // are 0x??BBGGRR (X on the Tezro) shows it as a plain copy. Blending
    // treats the two alike, so only the colours coming in are swapped
    // (commands, setColor, clears, gradients, texels): every pixel is the
    // same as without, with its red and blue exchanged. Set it before
    // drawing.
    void setSwapRedBlue(bool on) { swapRB = on; }

    // Draws into the caller's buffer instead of its own (a window's shared
    // image, so presenting needs no copy): stride must be frameWidth() and
    // rows at least frameHeight(). The frame so far is copied over. False
    // when the buffer does not fit. detachFrame() copies the frame back
    // and returns to the renderer's own buffer, before the caller's goes.
    bool attachFrame(uint32_t* buffer, int stride, int rows);
    const uint32_t* detachFrame();
    bool swapsRedBlue() const { return swapRB; }

    // Executes a list for its effect on the bitmap handles only. The chip
    // runs every list it shows, so handle settings made by a list nobody
    // rendered still count.
    void track(const uint32_t* words, uint32_t count);

    // 0xAARRGGBB per pixel (0xAABBGGRR with setSwapRedBlue), row by row,
    // frameWidth() x frameHeight(); the screen is the top left kWidth x
    // kHeight. The top byte is what blending left there.
    const uint32_t* pixels() const
    {
        flushPending();
        return frame;
    }
    // Pixels written or blended so far (clears, spans, single pixels),
    // for YIPHOP_BENCH.
    uint64_t pixelWrites;

    // Display list words with an opcode this renderer does not know.
    uint32_t unknownWords() const { return unknown; }

    // Canvas
    virtual void save();
    virtual void restore();
    virtual void setColor(uint32_t rgb);
    virtual void setAlpha(uint8_t alpha);
    virtual void setLineWidth(uint16_t sixteenths);
    virtual void setPointSize(uint16_t sixteenths);
    virtual void point(int16_t x, int16_t y);
    virtual void setClip(int16_t x, int16_t y, uint16_t w, uint16_t h);
    virtual void setBlend(BlendFactor src, BlendFactor dst);
    virtual void rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
    virtual void line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
    virtual void bitmap(int16_t x, int16_t y, uint32_t source, BitmapFormat format,
                        uint16_t width, uint16_t height);
    virtual void glyph(int16_t x, int16_t y, uint8_t font, uint8_t cell);
    virtual void glyph270(int16_t x, int16_t y, uint8_t font, uint8_t cell, uint16_t height);
    virtual void gradient(int16_t x0, int16_t y0, uint32_t rgb0,
                          int16_t x1, int16_t y1, uint32_t rgb1);

    // Screen
    virtual void resetState(uint32_t clearRgb);
    virtual void setLimit(const ScreenRect& box);
    virtual void clear();
    virtual void drawList(const uint32_t* words, uint32_t count);
    virtual void setFont(uint8_t handle, uint32_t source, BitmapFormat format,
                         uint16_t linestride, uint16_t width, uint16_t height);
    virtual void beginMeasure();
    virtual bool endMeasure(ScreenRect& box);

  private:
    struct Handle
    {
        uint32_t source;
        uint8_t format;
        uint32_t stride;
        uint32_t layoutHeight;
        uint8_t filter;
        uint8_t wrapX;
        uint8_t wrapY;
        uint32_t width;
        uint32_t height;
    };

    struct Context
    {
        uint8_t r, g, b, a;
        uint8_t clearR, clearG, clearB, clearA;
        uint8_t clearStencil;
        uint16_t lineWidth; // 1/16 pixel
        uint16_t pointSize; // 1/16 pixel
        int32_t scissorX, scissorY, scissorW, scissorH;
        uint8_t blendSrc, blendDst;
        uint8_t alphaFunc, alphaRef;
        uint8_t stencilFunc, stencilRef, stencilMask;
        uint8_t stencilFail, stencilPass;
        uint8_t stencilWriteMask;
        uint8_t colorMask; // r<<3 | g<<2 | b<<1 | a
        uint8_t handle;
        uint8_t cell;
        uint8_t vertexFormat;
        int32_t translateX, translateY; // 1/16 pixel
        int32_t transA, transB, transC, transD, transE, transF;
        uint32_t paletteSource;
    };

    void resetContext();
    // fresh: start from the reset state, as a list the chip shows does.
    void execute(const uint32_t* words, uint32_t count, bool fresh = true);
    void vertex(float x, float y, int handle, int cell);
    void clear(bool color, bool stencil);

    // Writes one source pixel with coverage at (x, y), applying the tests
    // and blending of the current context.
    void plot(int x, int y, uint8_t sr, uint8_t sg, uint8_t sb, uint8_t sa);
    void plotCoverage(int x, int y, float coverage);
    bool plainState() const;
    void fillSpan(int x, int y, int n, uint8_t sr, uint8_t sg, uint8_t sb, uint8_t sa);

    void drawPoint(float x, float y);
    void drawLine(float x0, float y0, float x1, float y1);
    void drawRect(float x0, float y0, float x1, float y1);
    void drawEdge(float x0, float y0, float x1, float y1);
    void drawBitmap(int x, int y, int handle, int cell);
    void drawBitmap(int x, int y, const Handle& h, int cell);

    // Clips a box to the limit and the scissor; false if nothing is left.
    // While measuring it collects the box instead and returns false.
    bool clipBox(int& x0, int& y0, int& x1, int& y1);
    bool texel(const Handle& h, uint32_t base, int u, int v,
               uint8_t& r, uint8_t& g, uint8_t& b, uint8_t& a) const;

    const uint8_t* ramG;
    uint32_t ramGSize;
    int width;     // columns in the frame
    int height;    // rows in the frame
    // The box the current drawing may touch: [limitX0, clipCols) x
    // [limitY0, clipRows).
    int limitX0;
    int limitY0;
    int clipCols;
    int clipRows;
    bool measuring;
    int measureX0, measureY0, measureX1, measureY1;
    uint32_t* frame;
    uint32_t* ownFrame; // frame, unless a buffer is attached
    bool swapRB;
    uint32_t inRgb(uint32_t rgb) const
    {
        return swapRB ? (rgb & 0xFF00FF00u) | ((rgb >> 16) & 255) | ((rgb & 255) << 16) : rgb;
    }
    // A colour clear not written yet: clear() records it, and each row is
    // filled just before something draws into it (fillPendingRow), or only
    // around an opaque span drawn over it (fillSpan), so the pixels under
    // an opaque background are written once. pixels() fills the rest. The
    // result is the same as clearing at once.
    uint8_t* rowPending;  // per row: [pendingX0, pendingX1) still to clear
    int pendingX0, pendingX1;
    int pendingY0, pendingY1; // rows that may be pending
    uint32_t pendingColor;
    void fillPendingRow(int y);
    void flushPending() const;
    uint8_t* stencilBuffer;

    Handle handles[32];
    Context ctx;
    Context stack[4];
    int stackDepth;

    int primitive; // BEGIN argument, -1 outside BEGIN/END
    float lastX, lastY;
    bool haveLast;

    uint32_t unknown;
    bool drawing;
};

#endif
