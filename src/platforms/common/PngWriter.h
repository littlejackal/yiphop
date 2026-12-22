#ifndef PNG_WRITER_H_
#define PNG_WRITER_H_

#include <inttypes.h>

// Writes 0x??RRGGBB pixels as an 8-bit RGB PNG. The image data goes into
// uncompressed deflate blocks: larger files, but no zlib needed, and the
// output is the same on every platform.
// stride: pixels per row in memory (0 means width).
// pixels: 0x??RRGGBB, or 0x??BBGGRR with swapRedBlue.
bool writePng(const char* path, const uint32_t* pixels, int width, int height, int stride = 0,
              bool swapRedBlue = false);

#endif
