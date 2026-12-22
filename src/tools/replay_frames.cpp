// Replays a recorded display session through the FT812 renderer and writes
// the last frame as PNG, so the renderer can be checked on a machine that
// cannot run yiphop yet (e.g. early in the IRIX port).
//
//   replay_frames RECORDING OUT.png
//
// RECORDING (written by yiphop --record-frames): for each shown display
// list "LIST", word count and words; at the end "RAMG", size and bytes (RAM_G
// as it was when the run ended). All numbers are little-endian 32-bit.

#include "Ft812Renderer.h"
#include "PngWriter.h"

#include <stdio.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>

static bool read32(FILE* f, uint32_t& v)
{
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4)
        return false;
    v = b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24);
    return true;
}

int main(int argc, char** argv)
{
    if (argc != 3 && argc != 4)
    {
        fprintf(stderr, "usage: replay_frames RECORDING OUT.png [TIMES]\n"
                        "TIMES renders the last frame that many times and prints ms per frame\n");
        return 2;
    }
    FILE* f = fopen(argv[1], "rb");
    if (f == NULL)
    {
        fprintf(stderr, "replay_frames: cannot open %s\n", argv[1]);
        return 1;
    }
    const uint32_t kRamGSize = 1024 * 1024;
    unsigned char* ramG = (unsigned char*)calloc(kRamGSize, 1);
    if (ramG == NULL)
        return 1;
    Ft812Renderer renderer(ramG, kRamGSize);
    char tag[4];
    bool haveRamG = false;
    static uint32_t list[Ft812Renderer::kDisplayListWords];
    static uint32_t last[Ft812Renderer::kDisplayListWords];
    uint32_t lastCount = 0;
    uint32_t lists = 0;
    while (fread(tag, 1, 4, f) == 4)
    {
        if (memcmp(tag, "RAMG", 4) == 0)
        {
            uint32_t size = 0;
            if (!read32(f, size) || size > kRamGSize || fread(ramG, 1, size, f) != size)
            {
                fprintf(stderr, "replay_frames: short RAM_G\n");
                return 1;
            }
            haveRamG = true;
            break;
        }
        if (memcmp(tag, "LIST", 4) != 0)
            break;
        uint32_t count = 0;
        if (!read32(f, count) || count > Ft812Renderer::kDisplayListWords)
            break;
        for (uint32_t i = 0; i < count; i++)
            if (!read32(f, list[i]))
                count = i;
        renderer.track(list, count);
        memcpy(last, list, count * 4);
        lastCount = count;
        lists++;
    }
    fclose(f);
    if (!haveRamG || lists == 0)
    {
        fprintf(stderr, "replay_frames: incomplete recording\n");
        return 1;
    }

    int times = argc == 4 ? atoi(argv[3]) : 1;
    if (times < 1)
        times = 1;
    struct timeval t0, t1;
    gettimeofday(&t0, 0);
    for (int i = 0; i < times; i++)
        renderer.render(last, lastCount);
    gettimeofday(&t1, 0);
    if (argc == 4)
    {
        double ms = (t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_usec - t0.tv_usec) / 1000.0;
        printf("replay_frames: %.2f ms per frame (%d renders)\n", ms / times, times);
    }
    if (!writePng(argv[2], renderer.pixels(), Ft812Renderer::kWidth, Ft812Renderer::kHeight))
    {
        fprintf(stderr, "replay_frames: cannot write %s\n", argv[2]);
        return 1;
    }
    printf("replay_frames: %u lists, %u unknown words\n", (unsigned)lists, (unsigned)renderer.unknownWords());
    return 0;
}
