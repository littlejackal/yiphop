#ifndef LIBS_NEWDISPLAY_CANVASTEXT_H_
#define LIBS_NEWDISPLAY_CANVASTEXT_H_

#include <inttypes.h>

class Canvas;

// CMD_TEXT and CMD_NUMBER on a Canvas: the same placement (OPT_CENTERX,
// OPT_CENTERY, OPT_RIGHTX, OPT_SIGNED, digit counts) and the same glyphs
// as the display-list expansion in DisplayList.cpp. length 0: the whole
// string.
void drawText(Canvas& canvas, int16_t x, int16_t y, uint8_t font, uint16_t options,
              const char* string, uint32_t length = 0);
// base 0: the one CMD_SETBASE last set.
void drawNumber(Canvas& canvas, int16_t x, int16_t y, uint8_t font, uint16_t options,
                int32_t n, uint32_t base = 0);

// A string read bottom to top, as label and bar draw it: the first
// character's box (height x height) has its top left at (x, y) and each
// next one is the previous character's width plus 1 higher. widths: the
// font's metric block. Characters whose box starts off screen are skipped.
void drawVerticalText(Canvas& canvas, int16_t x, int16_t y, uint8_t font,
                      const uint8_t* widths, uint16_t height, const char* string,
                      uint32_t length);

// The outline of a box, as the controls draw it with a closed LINE_STRIP:
// (x0, y0) to (x1, y0) to (x1, y1) to (x0, y1) and back.
void drawOutline(Canvas& canvas, int16_t x0, int16_t y0, int16_t x1, int16_t y1);

#endif
