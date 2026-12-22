#include "displayListCanvas.h"

#include "DisplayList.h"
#include "FT812.h"

namespace
{
// A bitmap handle no font or the gradient uses (fonts: 1-5; gradient: 15;
// ROM fonts: 16-31).
const uint8_t kBitmapHandle = 14;
} // namespace

DisplayListCanvas::DisplayListCanvas()
  : primitive(-1), run(false), runHandle(-1), runCell(-1), runRotation(0), runColor(false),
    runAlpha(false),
    color(0), alpha(255)
{
}

void DisplayListCanvas::closeRun()
{
    if (!run)
    {
        return;
    }
    end();
    API_RESTORE_CONTEXT();
    run = false;
    // Colour set during the run stays set, as without the run.
    if (runColor)
    {
        API_COLOR(color);
    }
    if (runAlpha)
    {
        API_COLOR_A(alpha);
    }
    runColor = false;
    runAlpha = false;
}

void DisplayListCanvas::begin(uint8_t kind)
{
    if (primitive == kind)
    {
        return;
    }
    end();
    API_BEGIN(kind);
    primitive = kind;
}

void DisplayListCanvas::end()
{
    if (primitive >= 0)
    {
        API_END();
        primitive = -1;
    }
}

void DisplayListCanvas::finish()
{
    closeRun();
    end();
}

void DisplayListCanvas::save()
{
    closeRun();
    API_SAVE_CONTEXT();
}

void DisplayListCanvas::restore()
{
    closeRun();
    API_RESTORE_CONTEXT();
}

void DisplayListCanvas::setColor(uint32_t rgb)
{
    API_COLOR(rgb);
    color = rgb;
    runColor = run;
}

void DisplayListCanvas::setAlpha(uint8_t alpha)
{
    API_COLOR_A(alpha);
    this->alpha = alpha;
    runAlpha = run;
}

void DisplayListCanvas::setLineWidth(uint16_t sixteenths)
{
    closeRun();
    API_LINE_WIDTH(sixteenths);
}

void DisplayListCanvas::setPointSize(uint16_t sixteenths)
{
    closeRun();
    API_POINT_SIZE(sixteenths);
}

void DisplayListCanvas::setClip(int16_t x, int16_t y, uint16_t w, uint16_t h)
{
    closeRun();
    API_SCISSOR_XY(x, y);
    API_SCISSOR_SIZE(w, h);
}

void DisplayListCanvas::setBlend(BlendFactor src, BlendFactor dst)
{
    closeRun();
    API_BLEND_FUNC((uint8_t)src, (uint8_t)dst);
}

void DisplayListCanvas::rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    closeRun();
    begin(RECTS);
    API_VERTEX2F(x0, y0);
    API_VERTEX2F(x1, y1);
}

void DisplayListCanvas::point(int16_t x, int16_t y)
{
    closeRun();
    begin(FTPOINTS);
    API_VERTEX2F(x, y);
}

void DisplayListCanvas::line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    closeRun();
    begin(LINES);
    API_VERTEX2F(x0, y0);
    API_VERTEX2F(x1, y1);
}

void DisplayListCanvas::bitmap(int16_t x, int16_t y, uint32_t source, BitmapFormat format,
                               uint16_t width, uint16_t height)
{
    closeRun();
    end();
    API_SAVE_CONTEXT();
    API_BITMAP_HANDLE(kBitmapHandle);
    displayList::setBitmap(source, (uint16_t)format, width, height);
    API_BEGIN(BITMAPS);
    API_VERTEX2F(x, y);
    API_END();
    API_RESTORE_CONTEXT();
}

void DisplayListCanvas::glyph(int16_t x, int16_t y, uint8_t font, uint8_t cell)
{
    font &= 31;
    cell &= 127;
    if (run && runRotation != 0)
    {
        closeRun();
    }
    if (x >= 0 && x <= 511 && y >= 0 && y <= 511)
    {
        begin(BITMAPS);
        API_VERTEX2II(x, y, font, cell);
        return;
    }
    if (!run)
    {
        end();
        API_SAVE_CONTEXT();
        run = true;
        runHandle = -1;
        runCell = -1;
        runRotation = 0;
    }
    begin(BITMAPS);
    if (runHandle != font)
    {
        API_BITMAP_HANDLE(font);
        runHandle = font;
    }
    if (runCell != cell)
    {
        API_CELL(cell);
        runCell = cell;
    }
    API_VERTEX2F(x, y);
}

void DisplayListCanvas::glyph270(int16_t x, int16_t y, uint8_t font, uint8_t cell,
                                 uint16_t height)
{
    font &= 31;
    cell &= 127;
    if (run && (runRotation != height || runHandle != font))
    {
        closeRun();
    }
    if (!run)
    {
        // BITMAP_SIZE changes the font's handle for good, as the controls'
        // own lists did; the rotation is context state, undone with the run.
        end();
        API_SAVE_CONTEXT();
        API_BITMAP_HANDLE(font);
        API_BITMAP_SIZE(NEAREST, BORDER, BORDER, height, height);
        API_BITMAP_ROTATE_270(height);
        run = true;
        runHandle = font;
        runCell = -1;
        runRotation = height;
    }
    begin(BITMAPS);
    if (x >= 0 && x <= 511 && y >= 0 && y <= 511)
    {
        API_VERTEX2II(x, y, font, cell);
        return;
    }
    if (runCell != cell)
    {
        API_CELL(cell);
        runCell = cell;
    }
    API_VERTEX2F(x, y);
}

void DisplayListCanvas::gradient(int16_t x0, int16_t y0, uint32_t rgb0,
                                 int16_t x1, int16_t y1, uint32_t rgb1)
{
    closeRun();
    end();
    displayList::gradient(x0, y0, rgb0, x1, y1, rgb1);
}

bool DisplayListCanvas::text(int16_t x, int16_t y, uint8_t font, uint16_t options,
                             const char* string, uint32_t length)
{
    closeRun();
    end();
    displayList::text(x, y, font, options, string, length);
    return true;
}
