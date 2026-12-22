#include "HostTestInput.h"
#include "yiphopLog.h"

#include <stdio.h>
#include <string.h>

namespace
{
const unsigned kRate = 44100;

unsigned le16(const unsigned char* p)
{
    return p[0] | ((unsigned)p[1] << 8);
}

uint32_t le32(const unsigned char* p)
{
    return le16(p) | ((uint32_t)le16(p + 2) << 16);
}
} // namespace

bool HostTestInput::load(const char* path)
{
    samples.clear();
    FILE* f = fopen(path, "rb");
    if (f == 0)
    {
        yiphopLog("yiphop: --audio-in: cannot open %s\n", path);
        return false;
    }
    std::vector<unsigned char> data;
    unsigned char buffer[4096];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
        data.insert(data.end(), buffer, buffer + n);
    fclose(f);

    bool formatOk = false;
    if (data.size() >= 12 && memcmp(&data[0], "RIFF", 4) == 0 && memcmp(&data[8], "WAVE", 4) == 0)
    {
        for (size_t at = 12; at + 8 <= data.size();)
        {
            size_t left = data.size() - at - 8;
            size_t size = le32(&data[at + 4]);
            if (size > left)
                size = left;
            if (memcmp(&data[at], "fmt ", 4) == 0 && size >= 16)
            {
                const unsigned char* p = &data[at + 8];
                channels = le16(p + 2);
                formatOk = le16(p) == 1 && (channels == 1 || channels == 2) && le32(p + 4) == kRate &&
                           le16(p + 14) == 16;
            }
            else if (memcmp(&data[at], "data", 4) == 0 && formatOk)
            {
                size_t count = size / 2 / channels * channels;
                samples.resize(count);
                for (size_t i = 0; i < count; i++)
                    samples[i] = (int16_t)le16(&data[at + 8 + i * 2]);
                break;
            }
            at += 8 + size + (size & 1);
        }
    }
    if (samples.empty())
    {
        yiphopLog("yiphop: --audio-in: %s is not a 16-bit 44.1 kHz mono or stereo WAV\n", path);
        return false;
    }
    start();
    return true;
}

void HostTestInput::start()
{
    position = 0;
    silence = (int)kRate;
}

void HostTestInput::read(int16_t* interleaved, int frames)
{
    for (int i = 0; i < frames; i++)
    {
        int16_t l = 0, r = 0;
        if (silence > 0)
            silence--;
        else
        {
            l = samples[position];
            r = samples[position + channels - 1];
            position += channels;
            if (position >= samples.size())
                position = 0;
        }
        interleaved[2 * i] = l;
        interleaved[2 * i + 1] = r;
    }
}
