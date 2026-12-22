#include "ByteSwap.h"

#include <string.h>

namespace
{
void swapField(uint8_t* p, int size)
{
    for (int i = 0; i < size / 2; i++)
    {
        uint8_t t = p[i];
        p[i] = p[size - 1 - i];
        p[size - 1 - i] = t;
    }
}

// The file header: id[2], type (u16), fwVersion[4], structureVersion[4], size (u16).
const size_t kHeaderTypeOffset = 2;
const size_t kHeaderSizeOffset = 12;

// Sequencer::strPattern after its header: two floats.
const size_t kPatternFloatsOffset = 16;
const size_t kPatternFloatsEnd = 24;
} // namespace

void swapFileStructRange(ByteSwapLayout layout, void* data, size_t from, size_t len)
{
    if (!hostIsBigEndian())
        return;

    const ByteSwapLayoutInfo& info = kByteSwapLayouts[layout];
    uint8_t* bytes = static_cast<uint8_t*>(data);
    for (uint16_t r = 0; r < info.runCount; r++)
    {
        const ByteSwapRun& run = info.runs[r];
        for (uint16_t i = 0; i < run.count; i++)
        {
            size_t at = run.offset + static_cast<size_t>(i) * run.size;
            if (at >= from && at + run.size <= len)
                swapField(bytes + at, run.size);
        }
    }
}

void swapFileStruct(ByteSwapLayout layout, void* data, size_t len)
{
    swapFileStructRange(layout, data, 0, len);
}

void swapFileHeader(void* data)
{
    if (!hostIsBigEndian())
        return;

    uint8_t* bytes = static_cast<uint8_t*>(data);
    swapField(bytes + kHeaderTypeOffset, 2);
    swapField(bytes + kHeaderSizeOffset, 2);
}

void swapPatternFile(void* data, size_t fileSize)
{
    if (!hostIsBigEndian() || fileSize < kPatternFloatsEnd)
        return;

    uint8_t* bytes = static_cast<uint8_t*>(data);
    swapFileHeader(bytes);
    for (size_t at = kPatternFloatsOffset; at < kPatternFloatsEnd; at += 4)
        swapField(bytes + at, 4);
    if (fileSize >= kPatternFloatsEnd + 4)
        swapField(bytes + fileSize - 4, 4);
}

void swapSamples16(void* data, size_t bytes)
{
    if (!hostIsBigEndian())
        return;

    uint8_t* p = static_cast<uint8_t*>(data);
    for (size_t i = 0; i + 1 < bytes; i += 2)
    {
        uint8_t t = p[i];
        p[i] = p[i + 1];
        p[i + 1] = t;
    }
}

int32_t readSamples16(FileSystem* fileSystem, void* dest, size_t bytes, FileSystem::FileHandle file)
{
    int32_t n = fileSystem->readFile(dest, bytes, file);
    if (n > 0)
        swapSamples16(dest, static_cast<size_t>(n));
    return n;
}

int32_t writeSamples16(FileSystem* fileSystem,
                       const void* data,
                       size_t bytes,
                       FileSystem::FileHandle file)
{
    if (!hostIsBigEndian())
        return fileSystem->writeFile(data, bytes, file);

    static uint8_t scratch[4096];
    const uint8_t* src = static_cast<const uint8_t*>(data);
    size_t done = 0;
    while (done < bytes)
    {
        size_t n = bytes - done;
        if (n > sizeof(scratch))
            n = sizeof(scratch);
        memcpy(scratch, src + done, n);
        swapSamples16(scratch, n);
        int32_t w = fileSystem->writeFile(scratch, n, file);
        if (w < 0)
            return done > 0 ? static_cast<int32_t>(done) : w;
        done += static_cast<size_t>(w);
        if (static_cast<size_t>(w) != n)
            break;
    }
    return static_cast<int32_t>(done);
}
