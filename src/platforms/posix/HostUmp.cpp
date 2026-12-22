#include "HostUmp.h"

int midi1MessageLength(uint8_t status)
{
    if (status < 0x80)
        return 0;
    if (status < 0xF0)
    {
        uint8_t kind = status & 0xF0;
        return (kind == 0xC0 || kind == 0xD0) ? 2 : 3;
    }
    switch (status)
    {
    case 0xF1:
    case 0xF3:
        return 2;
    case 0xF2:
        return 3;
    case 0xF0:
    case 0xF4:
    case 0xF5:
    case 0xF7:
    case 0xF9:
    case 0xFD:
        return 0;
    default:
        return 1; // F6, F8, FA-FC, FE, FF
    }
}

namespace
{
void put3(std::vector<uint8_t>& out, uint8_t a, uint8_t b, uint8_t c)
{
    out.push_back(a);
    out.push_back(b);
    out.push_back(c);
}

void midi2VoiceToMidi1(uint32_t w0, uint32_t w1, std::vector<uint8_t>& out)
{
    uint8_t kind = (uint8_t)((w0 >> 20) & 0xF);
    uint8_t channel = (uint8_t)((w0 >> 16) & 0xF);
    uint8_t index = (uint8_t)((w0 >> 8) & 0x7F); // note, controller, RPN bank
    uint8_t index2 = (uint8_t)(w0 & 0x7F);       // RPN index
    switch (kind)
    {
    case 0x8: // note off
        put3(out, (uint8_t)(0x80 | channel), index, (uint8_t)(w1 >> 25));
        break;
    case 0x9: // note on
    {
        uint8_t velocity = (uint8_t)(w1 >> 25);
        put3(out, (uint8_t)(0x90 | channel), index, velocity == 0 ? 1 : velocity);
        break;
    }
    case 0xA: // poly pressure
        put3(out, (uint8_t)(0xA0 | channel), index, (uint8_t)(w1 >> 25));
        break;
    case 0xB: // control change
        put3(out, (uint8_t)(0xB0 | channel), index, (uint8_t)(w1 >> 25));
        break;
    case 0x2: // registered controller (RPN)
    case 0x3: // assignable controller (NRPN)
    {
        uint8_t cc = (uint8_t)(0xB0 | channel);
        uint32_t value = w1 >> 18; // 14 bits
        bool rpn = kind == 0x2;
        put3(out, cc, rpn ? 101 : 99, (uint8_t)((w0 >> 8) & 0x7F));
        put3(out, cc, rpn ? 100 : 98, index2);
        put3(out, cc, 6, (uint8_t)(value >> 7));
        put3(out, cc, 38, (uint8_t)(value & 0x7F));
        break;
    }
    case 0xC: // program change, with the bank if its Bank Valid bit is set
        if (w0 & 1)
        {
            put3(out, (uint8_t)(0xB0 | channel), 0, (uint8_t)((w1 >> 8) & 0x7F));
            put3(out, (uint8_t)(0xB0 | channel), 32, (uint8_t)(w1 & 0x7F));
        }
        out.push_back((uint8_t)(0xC0 | channel));
        out.push_back((uint8_t)((w1 >> 24) & 0x7F));
        break;
    case 0xD: // channel pressure
        out.push_back((uint8_t)(0xD0 | channel));
        out.push_back((uint8_t)(w1 >> 25));
        break;
    case 0xE: // pitch bend: 32 bits to 14, LSB first
    {
        uint32_t value = w1 >> 18;
        put3(out, (uint8_t)(0xE0 | channel), (uint8_t)(value & 0x7F), (uint8_t)(value >> 7));
        break;
    }
    default: // per-note and relative controllers: nothing in MIDI 1.0
        break;
    }
}
} // namespace

int umpWords(uint32_t word)
{
    static const int words[16] = { 1, 1, 1, 2, 2, 4, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4 };
    return words[word >> 28];
}

void midi1ToUmp(const uint8_t* bytes, size_t count, std::vector<uint32_t>& out, unsigned group)
{
    uint32_t groupBits = (uint32_t)(group & 0xF) << 24;
    uint8_t running = 0;
    size_t i = 0;
    while (i < count)
    {
        uint8_t status = bytes[i];
        if (status < 0x80)
        {
            if (running == 0)
            {
                i++; // a data byte with no status: dropped
                continue;
            }
            status = running;
        }
        else
        {
            i++;
            if (status == 0xF0) // SysEx: skipped up to its end
            {
                while (i < count && bytes[i] != 0xF7 && (bytes[i] < 0x80 || bytes[i] >= 0xF8))
                    i++;
                if (i < count && bytes[i] == 0xF7)
                    i++;
                running = 0;
                continue;
            }
            if (status < 0xF0)
                running = status;
            else if (status < 0xF8)
                running = 0; // system common cancels running status
        }
        int length = midi1MessageLength(status);
        if (length == 0)
            continue;
        uint8_t data[2] = { 0, 0 };
        int have = 0;
        while (have < length - 1 && i < count && bytes[i] < 0x80)
            data[have++] = bytes[i++];
        if (have < length - 1)
            continue; // cut short
        uint32_t type = status < 0xF0 ? 0x20000000u : 0x10000000u;
        out.push_back(type | groupBits | ((uint32_t)status << 16) | ((uint32_t)data[0] << 8) |
                      data[1]);
    }
}

void umpToMidi1(const uint32_t* words, size_t count, std::vector<uint8_t>& out)
{
    size_t i = 0;
    while (i < count)
    {
        uint32_t w0 = words[i];
        int n = umpWords(w0);
        if (i + n > count)
            break;
        uint32_t type = w0 >> 28;
        if (type == 0x1 || type == 0x2)
        {
            uint8_t status = (uint8_t)(w0 >> 16);
            int length = midi1MessageLength(status);
            if (status >= 0x80 && length > 0 && (type == 0x2) == (status < 0xF0))
            {
                out.push_back(status);
                if (length > 1)
                    out.push_back((uint8_t)((w0 >> 8) & 0x7F));
                if (length > 2)
                    out.push_back((uint8_t)(w0 & 0x7F));
            }
        }
        else if (type == 0x4)
            midi2VoiceToMidi1(w0, words[i + 1], out);
        i += n;
    }
}
