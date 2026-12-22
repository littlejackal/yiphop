#include "PngWriter.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
uint32_t crcTable[256];
bool crcReady = false;

uint32_t crc(uint32_t c, const uint8_t* data, uint32_t length)
{
    if (!crcReady)
    {
        for (uint32_t n = 0; n < 256; n++)
        {
            uint32_t v = n;
            for (int k = 0; k < 8; k++)
                v = (v & 1) ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            crcTable[n] = v;
        }
        crcReady = true;
    }
    for (uint32_t i = 0; i < length; i++)
        c = crcTable[(c ^ data[i]) & 255] ^ (c >> 8);
    return c;
}

void put32(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

bool chunk(FILE* f, const char* type, const uint8_t* data, uint32_t length)
{
    uint8_t head[8];
    put32(head, length);
    memcpy(head + 4, type, 4);
    uint32_t c = crc(0xFFFFFFFFu, head + 4, 4);
    c = crc(c, data, length) ^ 0xFFFFFFFFu;
    uint8_t tail[4];
    put32(tail, c);
    return fwrite(head, 1, 8, f) == 8 && (length == 0 || fwrite(data, 1, length, f) == length) &&
           fwrite(tail, 1, 4, f) == 4;
}
} // namespace

bool writePng(const char* path, const uint32_t* pixels, int width, int height, int stride,
              bool swapRedBlue)
{
    uint32_t rowBytes = 1 + 3 * (uint32_t)width;
    uint32_t rawSize = rowBytes * (uint32_t)height;
    uint8_t* raw = (uint8_t*)malloc(rawSize);
    if (raw == NULL)
        return false;
    for (int y = 0; y < height; y++)
    {
        uint8_t* row = raw + y * rowBytes;
        row[0] = 0; // no filter
        for (int x = 0; x < width; x++)
        {
            uint32_t p = pixels[y * (stride > 0 ? stride : width) + x];
            row[1 + 3 * x] = (uint8_t)(swapRedBlue ? p : p >> 16);
            row[2 + 3 * x] = (uint8_t)(p >> 8);
            row[3 + 3 * x] = (uint8_t)(swapRedBlue ? p >> 16 : p);
        }
    }

    // zlib stream of stored blocks (at most 65535 bytes each)
    uint32_t blocks = (rawSize + 65534) / 65535;
    uint32_t zSize = 2 + rawSize + blocks * 5 + 4;
    uint8_t* z = (uint8_t*)malloc(zSize);
    if (z == NULL)
    {
        free(raw);
        return false;
    }
    uint8_t* p = z;
    *p++ = 0x78;
    *p++ = 0x01;
    uint32_t a = 1, b = 0;
    for (uint32_t off = 0; off < rawSize;)
    {
        uint32_t n = rawSize - off;
        if (n > 65535)
            n = 65535;
        *p++ = (off + n == rawSize) ? 1 : 0;
        *p++ = (uint8_t)n;
        *p++ = (uint8_t)(n >> 8);
        *p++ = (uint8_t)~n;
        *p++ = (uint8_t)(~n >> 8);
        memcpy(p, raw + off, n);
        for (uint32_t i = 0; i < n; i++)
        {
            a = (a + raw[off + i]) % 65521;
            b = (b + a) % 65521;
        }
        p += n;
        off += n;
    }
    put32(p, (b << 16) | a);
    p += 4;

    FILE* f = fopen(path, "wb");
    bool ok = f != NULL;
    if (ok)
    {
        static const uint8_t signature[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
        uint8_t ihdr[13];
        put32(ihdr, (uint32_t)width);
        put32(ihdr + 4, (uint32_t)height);
        ihdr[8] = 8;  // bit depth
        ihdr[9] = 2;  // RGB
        ihdr[10] = 0;
        ihdr[11] = 0;
        ihdr[12] = 0;
        ok = fwrite(signature, 1, 8, f) == 8 && chunk(f, "IHDR", ihdr, 13) &&
             chunk(f, "IDAT", z, (uint32_t)(p - z)) && chunk(f, "IEND", NULL, 0);
        ok = (fclose(f) == 0) && ok;
    }
    free(z);
    free(raw);
    return ok;
}
