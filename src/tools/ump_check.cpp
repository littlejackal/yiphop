// Checks the conversion between MIDI 1.0 bytes and Universal MIDI Packets
// (src/platforms/posix/HostUmp.cpp) on fixed cases; run by tests/midi.sh.
// Prints each case that fails and exits 1 if any did.
#include "HostUmp.h"

#include <stdio.h>
#include <string.h>

namespace
{
int failures = 0;

void showBytes(const char* what, const std::vector<uint8_t>& v)
{
    printf("  %s:", what);
    for (size_t i = 0; i < v.size(); i++)
        printf(" %02X", v[i]);
    printf("\n");
}

void showWords(const char* what, const std::vector<uint32_t>& v)
{
    printf("  %s:", what);
    for (size_t i = 0; i < v.size(); i++)
        printf(" %08X", (unsigned)v[i]);
    printf("\n");
}

void toUmp(const char* name, const uint8_t* in, size_t n, const uint32_t* expect, size_t m)
{
    std::vector<uint32_t> got;
    midi1ToUmp(in, n, got);
    std::vector<uint32_t> want(expect, expect + m);
    if (got != want)
    {
        printf("FAIL out: %s\n", name);
        showWords("want", want);
        showWords("got ", got);
        failures++;
    }
}

void toMidi1(const char* name, const uint32_t* in, size_t n, const uint8_t* expect, size_t m)
{
    std::vector<uint8_t> got;
    umpToMidi1(in, n, got);
    std::vector<uint8_t> want(expect, expect + m);
    if (got != want)
    {
        printf("FAIL in: %s\n", name);
        showBytes("want", want);
        showBytes("got ", got);
        failures++;
    }
}
} // namespace

#define N(a) (sizeof(a) / sizeof((a)[0]))

int main()
{
    {
        const uint8_t in[] = { 0x90, 0x3C, 0x64, 0x80, 0x3C, 0x00, 0xC5, 0x07, 0xE0, 0x00, 0x40 };
        const uint32_t out[] = { 0x20903C64, 0x20803C00, 0x20C50700, 0x20E00040 };
        toUmp("channel voice to type 2", in, N(in), out, N(out));
    }
    {
        const uint8_t in[] = { 0xF8, 0xFA, 0xF2, 0x10, 0x02, 0xFC };
        const uint32_t out[] = { 0x10F80000, 0x10FA0000, 0x10F21002, 0x10FC0000 };
        toUmp("system to type 1", in, N(in), out, N(out));
    }
    {
        const uint8_t in[] = { 0x90, 0x3C, 0x64, 0x3E, 0x50, 0xF0, 0x7E, 0x01, 0xF7, 0xB1, 0x07, 0x7F };
        const uint32_t out[] = { 0x20903C64, 0x20903E50, 0x20B1077F };
        toUmp("running status; SysEx skipped", in, N(in), out, N(out));
    }
    {
        const uint8_t in[] = { 0x90, 0x3C };
        toUmp("message cut short dropped", in, N(in), 0, 0);
    }
    {
        std::vector<uint32_t> got;
        const uint8_t in[] = { 0xF8 };
        midi1ToUmp(in, 1, got, 6);
        if (got.size() != 1 || got[0] != 0x16F80000)
        {
            printf("FAIL out: group 6\n");
            failures++;
        }
    }
    {
        const uint32_t in[] = { 0x20903C64, 0x10F80000, 0x10F21002, 0x20C50700 };
        const uint8_t out[] = { 0x90, 0x3C, 0x64, 0xF8, 0xF2, 0x10, 0x02, 0xC5, 0x07 };
        toMidi1("types 1 and 2", in, N(in), out, N(out));
    }
    {
        // The UDP spec's example A.1.3: MIDI 2.0 note on and off, group 6,
        // channel 1, note 0x40, velocities 0x1234 and 0x0100.
        const uint32_t in[] = { 0x46904000, 0x12340000, 0x46804000, 0x01000000 };
        const uint8_t out[] = { 0x90, 0x40, 0x09, 0x80, 0x40, 0x00 };
        toMidi1("MIDI 2.0 note on and off", in, N(in), out, N(out));
    }
    {
        const uint32_t in[] = { 0x40903C00, 0x00010000 };
        const uint8_t out[] = { 0x90, 0x3C, 0x01 };
        toMidi1("MIDI 2.0 note on, tiny velocity, stays a note on", in, N(in), out, N(out));
    }
    {
        const uint32_t in[] = { 0x40B30700, 0x80000000, 0x40D20000, 0xFFFFFFFF, 0x40E10000,
                                0x80000000 };
        const uint8_t out[] = { 0xB3, 0x07, 0x40, 0xD2, 0x7F, 0xE1, 0x00, 0x40 };
        toMidi1("MIDI 2.0 CC, channel pressure, pitch bend centre", in, N(in), out, N(out));
    }
    {
        const uint32_t in[] = { 0x40C00001, 0x05000102 };
        const uint8_t out[] = { 0xB0, 0x00, 0x01, 0xB0, 0x20, 0x02, 0xC0, 0x05 };
        toMidi1("MIDI 2.0 program change with bank", in, N(in), out, N(out));
    }
    {
        const uint32_t in[] = { 0x40200002, 0x80000000 };
        const uint8_t out[] = { 0xB0, 101, 0x00, 0xB0, 100, 0x02, 0xB0, 6, 0x40, 0xB0, 38, 0x00 };
        toMidi1("MIDI 2.0 RPN as four controllers", in, N(in), out, N(out));
    }
    {
        // Utility (NOOP), a SysEx-7 UMP (2 words), a stream message (4 words),
        // then a note: only the note comes out.
        const uint32_t in[] = { 0x00000000, 0x30010000, 0x00000000, 0xF0000000, 0, 0, 0,
                                0x20913C64 };
        const uint8_t out[] = { 0x91, 0x3C, 0x64 };
        toMidi1("other types skipped by size", in, N(in), out, N(out));
    }
    {
        const uint32_t in[] = { 0x20903C64, 0x40903C00 };
        const uint8_t out[] = { 0x90, 0x3C, 0x64 };
        toMidi1("UMP cut short dropped", in, N(in), out, N(out));
    }
    if (failures == 0)
        printf("all UMP cases pass\n");
    return failures == 0 ? 0 : 1;
}
