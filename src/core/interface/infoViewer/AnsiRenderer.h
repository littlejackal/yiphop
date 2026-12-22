#ifndef INTERFACE_INFOVIEWER_ANSIRENDERER_H_
#define INTERFACE_INFOVIEWER_ANSIRENDERER_H_

#include <cstddef>
#include <inttypes.h>

namespace AnsiRenderer
{
static const int kMaxCols = 100;
static const int kDefaultCols = 80;
static const int kMaxRows = 1000;
static const int kGlyphWidth = 8;
static const int kGlyphHeight = 16;
static const int kVisibleRows = 24;
static const int kViewportWidth = kMaxCols * kGlyphWidth;      // 800 px
static const int kViewportHeight = kVisibleRows * kGlyphHeight; // 384 px
static const uint32_t kFontBytes = 256 * kGlyphHeight;         // 4096 B

struct Cell
{
    uint8_t ch;   // 0..255 CP437 / Amiga glyph index
    uint8_t attr; // bits 0..3: fg (0..15), bits 4..7: bg (0..15)
};

struct SauceInfo
{
    SauceInfo() : present(false), width(0), height(0), iceColors(false), fontName() {}

    bool present;
    uint16_t width;
    uint16_t height;
    bool iceColors;
    char fontName[23]; // 22-byte TInfoS + NUL
};

struct ParseResult
{
    ParseResult() : cols(kDefaultCols), rows(1), sauce() {}

    int cols;
    int rows;
    SauceInfo sauce;
};

// Parse trailing SAUCE00 metadata (if present) and return body length excluding SAUCE/COMNT/0x1A.
size_t parseSauce(const uint8_t* data, size_t len, SauceInfo& outSauce);

// Returns true if raw buffer contains ANSI CSI escapes or raw 8-bit CP437/Amiga bytes (>= 0x80).
bool looksLikeAnsiOrArt(const uint8_t* data, size_t len);

// Parse raw ANSI / CP437 / Amiga ASCII stream into a cols x rows cell grid.
// gridCapacity must hold at least kMaxCols * kMaxRows cells (or desired maxRows * cols).
ParseResult parse(const uint8_t* data, size_t len, Cell* grid, size_t gridCapacity);

// Render one text row (16 scanlines x 800 px RGB565 = 12,800 uint16_t) using a 4 KB 8x16 1-bit font.
void renderRowRgb565(const Cell* grid,
                     int cols,
                     int totalRows,
                     int rowIdx,
                     const uint8_t* font4k,
                     uint16_t* outPixels);

// Map a SAUCE TInfoS font name to its .fnt filename in /System/Fonts/Ansi/ (defaults to Topaz).
const char* preferredFontFilename(const char* sauceFontName);

} // namespace AnsiRenderer

#endif /* INTERFACE_INFOVIEWER_ANSIRENDERER_H_ */
