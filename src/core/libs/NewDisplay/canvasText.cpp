#include "canvasText.h"

#include <string.h>

#include "Canvas.h"
#include "DisplayList.h"

namespace
{
void glyphs(Canvas& canvas, int32_t x, int32_t y, uint8_t font, uint16_t options,
            const uint8_t* characters, uint32_t count)
{
    const uint8_t* metrics = displayList::layoutText(x, y, font, options, characters, count);
    if (metrics == NULL)
    {
        return;
    }
    for (uint32_t i = 0; i < count; i++)
    {
        uint8_t character = characters[i];
        canvas.glyph((int16_t)x, (int16_t)y, font, character & 127);
        x += metrics[character];
    }
}
} // namespace

void drawText(Canvas& canvas, int16_t x, int16_t y, uint8_t font, uint16_t options,
              const char* string, uint32_t length)
{
    if (canvas.text(x, y, font, options, string, length))
    {
        return;
    }
    if (string == NULL)
    {
        string = "";
    }
    uint32_t count = strlen(string);
    if (length != 0 && length < count)
    {
        count = length;
    }
    glyphs(canvas, x, y, font, options, (const uint8_t*)string, count);
}

void drawNumber(Canvas& canvas, int16_t x, int16_t y, uint8_t font, uint16_t options, int32_t n,
                uint32_t base)
{
    char buffer[displayList::kNumberBufferSize];
    uint32_t length = 0;
    const char* digits = displayList::formatNumber(buffer, options, n, length, base);
    glyphs(canvas, x, y, font, options, (const uint8_t*)digits, length);
}

void drawOutline(Canvas& canvas, int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    canvas.line(x0, y0, x1, y0);
    canvas.line(x1, y0, x1, y1);
    canvas.line(x1, y1, x0, y1);
    canvas.line(x0, y1, x0, y0);
}

void drawVerticalText(Canvas& canvas, int16_t x, int16_t y, uint8_t font,
                      const uint8_t* widths, uint16_t height, const char* string,
                      uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
    {
        const uint8_t character = (uint8_t)string[i];
        if (x >= 0 && x <= 799 && y >= 0 && y <= 479 && character >= 32)
        {
            canvas.glyph270(x, y, font, character, height);
        }
        if (character < 148)
        {
            y -= widths[character] + 1;
        }
    }
}
