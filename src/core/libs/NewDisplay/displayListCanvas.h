#ifndef LIBS_NEWDISPLAY_DISPLAYLISTCANVAS_H_
#define LIBS_NEWDISPLAY_DISPLAYLISTCANVAS_H_

#include "Canvas.h"

// A Canvas that writes FT812 display-list words through the API_* calls,
// into the open capture (displayList::capture). It is how controls ported
// to Canvas still make a display list (--draw lists, --record-frames).
// Primitives of one kind in a row share one BEGIN/END; call finish() at
// the end of the control. Glyphs take one word (VERTEX2II) where they can,
// so that text-heavy controls fit the chip's 8 KB list; past x or y 511 the
// handle and cell are set inside a SAVE/RESTORE that ends with the run.
// Rotated glyphs (glyph270) share one such run per font and height.
class DisplayListCanvas : public Canvas
{
  public:
    DisplayListCanvas();
    void finish();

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
    virtual bool text(int16_t x, int16_t y, uint8_t font, uint16_t options,
                      const char* string, uint32_t length);

  private:
    void begin(uint8_t primitive);
    void end();
    // Ends a run of glyphs that changed the bitmap handle or cell.
    void closeRun();
    int primitive; // open BEGIN, -1 if none
    bool run;      // SAVE_CONTEXT open for a run of glyphs
    int runHandle, runCell;
    uint16_t runRotation; // glyph270's height in a rotated run, 0 if plain
    bool runColor, runAlpha; // set during the run: set again after it
    uint32_t color;
    uint8_t alpha;
};

#endif
