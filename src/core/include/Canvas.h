#ifndef INCLUDE_CANVAS_H_
#define INCLUDE_CANVAS_H_

#include <inttypes.h>

// What the display controls draw with (M4): a small set of 2D operations
// in screen pixels, in place of FT812 display-list words.
//
// The state model is the FT812's on purpose, so that a control ported from
// API_* calls draws the same pixels: colour, alpha, line width, clip and
// blend stay set until changed, also from one control to the next, and
// save()/restore() keep and bring back all of it. Two implementations:
// DisplayListCanvas (core) writes FT812 display-list words; the host's
// Ft812Renderer draws straight into the frame with its rasteriser.
class Canvas
{
  public:
    // Blend factors, numbered as the FT812's BLEND_FUNC.
    enum BlendFactor
    {
        kZero = 0,
        kOne = 1,
        kSrcAlpha = 2,
        kDstAlpha = 3,
        kOneMinusSrcAlpha = 4,
        kOneMinusDstAlpha = 5
    };

    // Bitmap formats, numbered as the FT812's BITMAP_LAYOUT.
    enum BitmapFormat
    {
        kARGB1555 = 0,
        kL1 = 1,
        kL4 = 2,
        kL8 = 3,
        kARGB4 = 6,
        kRGB565 = 7,
        kL2 = 17
    };

    virtual ~Canvas() {}

    virtual void save() = 0;
    virtual void restore() = 0;

    virtual void setColor(uint32_t rgb) = 0;
    virtual void setAlpha(uint8_t alpha) = 0;
    // In 1/16 pixel. Also the corner radius of rectangles.
    virtual void setLineWidth(uint16_t sixteenths) = 0;
    // Diameter of point(), in 1/16 pixel.
    virtual void setPointSize(uint16_t sixteenths) = 0;
    virtual void setClip(int16_t x, int16_t y, uint16_t w, uint16_t h) = 0;
    virtual void setBlend(BlendFactor src, BlendFactor dst) = 0;

    // Corners at (x0, y0) and (x1, y1) as given to the FT812's RECTS,
    // rounded by the line width.
    virtual void rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1) = 0;
    // A round dot centred on (x, y), as wide as the point size.
    virtual void point(int16_t x, int16_t y) = 0;
    // Round-capped, as wide as the line width.
    virtual void line(int16_t x0, int16_t y0, int16_t x1, int16_t y1) = 0;
    // An image in graphics memory (RAM_G while the FT812 layout is kept).
    virtual void bitmap(int16_t x, int16_t y, uint32_t source, BitmapFormat format,
                        uint16_t width, uint16_t height) = 0;
    // One character cell of a loaded font, top left at (x, y). Text
    // layout is drawText() (canvasText.h).
    virtual void glyph(int16_t x, int16_t y, uint8_t font, uint8_t cell) = 0;
    // The same, turned a quarter turn anticlockwise (it reads bottom to
    // top), in a height x height box at (x, y): what the FT812 draws with
    // BITMAP_SIZE(height, height) and BITMAP_ROTATE_270(height). height is
    // the font's. Vertical text is drawVerticalText() (canvasText.h).
    virtual void glyph270(int16_t x, int16_t y, uint8_t font, uint8_t cell,
                          uint16_t height) = 0;
    // The FT812's CMD_GRADIENT: the whole clip area, rgb0 at (x0, y0)
    // blending into rgb1 at (x1, y1).
    virtual void gradient(int16_t x0, int16_t y0, uint32_t rgb0,
                          int16_t x1, int16_t y1, uint32_t rgb1) = 0;

    // Lets a canvas take whole strings (DisplayListCanvas hands them to the
    // coprocessor expansion). False: drawText() lays out glyphs instead.
    virtual bool text(int16_t x, int16_t y, uint8_t font, uint16_t options,
                      const char* string, uint32_t length)
    {
        (void)x; (void)y; (void)font; (void)options; (void)string; (void)length;
        return false;
    }
};

// A box on screen, half open: [x0, x1) x [y0, y1).
struct ScreenRect
{
    int16_t x0, y0, x1, y1;
};

// The frame the compositor (cDisplay) keeps: a Canvas whose pixels stay
// from one frame to the next, so that only what changed is drawn again.
class Screen : public Canvas
{
  public:
    static const int16_t kWidth = 800;
    static const int16_t kHeight = 480;

    // The state a control starts from: the FT812's after reset, with
    // whole-pixel vertices and the given clear colour.
    virtual void resetState(uint32_t clearRgb) = 0;
    // Nothing is drawn outside this box, whatever the clip says.
    virtual void setLimit(const ScreenRect& box) = 0;
    // Fills the clip (within the limit) with the clear colour.
    virtual void clear() = 0;
    // Draws an FT812 display list from the current state: the controls
    // not yet ported, and the whole-screen test frames.
    virtual void drawList(const uint32_t* words, uint32_t count) = 0;
    // Points bitmap handle `handle` at a font's glyphs, as the FT812's
    // BITMAP_SOURCE, BITMAP_LAYOUT(_H) and BITMAP_SIZE(_H) words would
    // (nearest, border, no high bits). Kept until set again; glyph() draws
    // with it.
    virtual void setFont(uint8_t handle, uint32_t source, BitmapFormat format,
                         uint16_t linestride, uint16_t width, uint16_t height) = 0;

    // Between the two, nothing is drawn: the box everything would have
    // touched is collected. Returns false when nothing would be drawn.
    virtual void beginMeasure() = 0;
    virtual bool endMeasure(ScreenRect& box) = 0;
};

#endif /* INCLUDE_CANVAS_H_ */
