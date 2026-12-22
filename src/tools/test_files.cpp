// Makes files for tests/files.sh, and prints files in a form that can be
// compared between systems.
//
//   test_files mod OUT            a small ProTracker module (4 channels)
//   test_files it OUT             a small Impulse Tracker module
//   test_files old VERSION FILE   rewrite FILE (a project, pattern or
//                                 instrument of the current version) as that
//                                 version of its format, as old firmware
//                                 would have saved the same settings
//   test_files plain FILE         print FILE, an instrument without the two
//                                 fields that change between systems: the
//                                 sample's address in memory and the CRC
//
// Plain C++98: builds on every target. The files' words are written byte by
// byte, so they are the same on every system.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

namespace
{
typedef std::string Bytes;

void le16(Bytes& b, unsigned v)
{
    b += (char)(v & 0xff);
    b += (char)((v >> 8) & 0xff);
}

void le32(Bytes& b, unsigned long v)
{
    le16(b, (unsigned)(v & 0xffff));
    le16(b, (unsigned)((v >> 16) & 0xffff));
}

void be16(Bytes& b, unsigned v)
{
    b += (char)((v >> 8) & 0xff);
    b += (char)(v & 0xff);
}

void text(Bytes& b, const char* s, size_t field)
{
    Bytes t(s);
    t.resize(field, '\0');
    b += t;
}

void set32(Bytes& b, size_t at, unsigned long v)
{
    Bytes t;
    le32(t, v);
    b.replace(at, 4, t);
}

bool readFile(const char* path, Bytes& out)
{
    FILE* f = fopen(path, "rb");
    if (f == 0)
        return false;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        out.append(buf, n);
    fclose(f);
    return true;
}

bool writeFile(const char* path, const Bytes& b)
{
    FILE* f = fopen(path, "wb");
    if (f == 0)
        return false;
    bool ok = fwrite(b.data(), 1, b.size(), f) == b.size();
    return fclose(f) == 0 && ok;
}

// A decaying sawtooth; PERIOD samples a cycle.
int saw(int i, int length, int period, int top)
{
    int level = top * (length - i) / length;
    return level * 2 * (i % period) / period - level;
}

// ----------------------------------------------------------------------------
// MOD: signed 8-bit samples, big-endian words, 64 rows of 4 channels.

struct ModSample
{
    int slot; // 1-31
    const char* name;
    int words;
    int volume; // 0-64
    int loopStart, loopLength; // in words; length 1: no loop
    int period;                // of the waveform
};

const ModSample kModSamples[] = {
    { 1, "one shot", 4000, 64, 0, 1, 64 },
    { 2, "loop", 2000, 40, 500, 1500, 100 },
    { 3, "", 1000, 20, 0, 1, 32 },
    { 17, "seventeen", 3000, 64, 0, 1, 80 } // above 15: a bit in another byte
};
const int kModSampleCount = sizeof kModSamples / sizeof kModSamples[0];

const int kModPeriods[] = { 856, 762, 678, 640, 570, 508, 453, 428, 381, 339, 320, 285,
                            254, 226, 214, 190, 170, 160, 143, 127, 113 };
const int kModPeriodCount = sizeof kModPeriods / sizeof kModPeriods[0];

void modCell(Bytes& b, int sample, int period, int fx, int value)
{
    b += (char)((sample & 0xf0) | (period >> 8));
    b += (char)(period & 0xff);
    b += (char)(((sample & 0x0f) << 4) | fx);
    b += (char)value;
}

Bytes makeMod()
{
    Bytes b;
    text(b, "test module", 20);
    for (int slot = 1; slot <= 31; slot++)
    {
        const ModSample* s = 0;
        for (int i = 0; i < kModSampleCount; i++)
            if (kModSamples[i].slot == slot)
                s = &kModSamples[i];
        text(b, s ? s->name : "", 22);
        be16(b, s ? s->words : 0);
        b += '\0'; // finetune
        b += (char)(s ? s->volume : 0);
        be16(b, s ? s->loopStart : 0);
        be16(b, s ? s->loopLength : 1);
    }

    static const int order[] = { 0, 2, 1, 2 };
    b += (char)4;
    b += (char)127;
    for (int i = 0; i < 128; i++)
        b += (char)(i < 4 ? order[i] : 0);
    b += "M.K.";

    for (int pattern = 0; pattern < 3; pattern++)
        for (int row = 0; row < 64; row++)
            for (int ch = 0; ch < 4; ch++)
            {
                int note = row / 4 + ch * 3 + pattern;
                int period = kModPeriods[note % kModPeriodCount];
                if (pattern == 0 && row == 0 && ch == 0)
                    modCell(b, 1, period, 0xf, 150); // tempo
                else if (row % 4 != ch)
                    modCell(b, 0, 0, 0, 0);
                else if (ch == 0)
                    modCell(b, 1, period, 0, 0);
                else if (ch == 1) // the instrument is left out on some rows
                    modCell(b, row % 8 < 4 ? 2 : 0, period, row % 16 < 8 ? 0 : 0x3, 0x20);
                else if (ch == 2)
                    modCell(b, 3, period, 0xc, row); // volume
                else if (pattern == 2 && row == 47)
                    modCell(b, 17, period, 0xd, 0); // break
                else
                    modCell(b, 17, period, 0x9, row); // sample offset
            }

    for (int i = 0; i < kModSampleCount; i++)
        for (int n = 0; n < kModSamples[i].words * 2; n++)
            b += (char)saw(n, kModSamples[i].words * 2, kModSamples[i].period, 120);
    return b;
}

// ----------------------------------------------------------------------------
// IT: little-endian, packed patterns.

struct ItSample
{
    const char* name;
    int length;
    int flags; // 1 there, 2 16-bit, 0x10 loop, 0x40 ping-pong
    int volume;
    int loopStart, loopEnd;
    unsigned long speed; // of C-5
    int period;
};

const ItSample kItSamples[] = {
    { "16 bit", 8000, 0x03, 64, 0, 0, 44100, 100 },
    { "16 bit loop", 6000, 0x13, 48, 1000, 5000, 22050, 80 },
    { "8 bit", 5000, 0x01, 64, 0, 0, 22050, 50 },
    { "8 bit ping-pong", 4000, 0x51, 32, 500, 3500, 16726, 64 },
    { "very low", 2000, 0x03, 64, 0, 0, 8363, 64 } // over two octaves down
};
const int kItSampleCount = sizeof kItSamples / sizeof kItSamples[0];

Bytes makeIt()
{
    const int patterns = 2;
    static const int order[] = { 0, 1, 0, 255 };
    const int orders = 4;

    Bytes b("IMPM");
    text(b, "test module", 26);
    le16(b, 0x1004);
    le16(b, orders);
    le16(b, kItSampleCount); // instruments
    le16(b, kItSampleCount); // samples
    le16(b, patterns);
    le16(b, 0x0217);
    le16(b, 0x0200);
    le16(b, 1 | 4 | 8); // stereo, instruments, linear slides
    le16(b, 0);
    b += (char)128;
    b += (char)48;
    b += (char)6;
    b += (char)140; // tempo
    b += (char)128;
    b += '\0';
    le16(b, 0);
    le32(b, 0);
    le32(b, 0);
    b.append(64, (char)32);
    b.append(64, (char)64);
    for (int i = 0; i < orders; i++)
        b += (char)order[i];
    const size_t offsets = b.size();
    b.append((size_t)(kItSampleCount * 2 + patterns) * 4, '\0');

    for (int i = 0; i < kItSampleCount; i++)
    {
        set32(b, offsets + i * 4, b.size());
        const size_t start = b.size();
        b += "IMPI";
        b.append(0x18 - 4, '\0');
        b += (char)(i == 2 ? 96 : 128); // global volume
        b += (char)32;
        b.append(6, '\0');
        text(b, kItSamples[i].name, 26);
        b.append(6, '\0');
        for (int note = 0; note < 120; note++)
        {
            b += (char)note;
            b += (char)(i + 1);
        }
        b.resize(start + 554, '\0');
    }

    size_t pointers[kItSampleCount];
    for (int i = 0; i < kItSampleCount; i++)
    {
        const ItSample& s = kItSamples[i];
        set32(b, offsets + (kItSampleCount + i) * 4, b.size());
        b += "IMPS";
        b.append(13, '\0');
        b += (char)64;
        b += (char)s.flags;
        b += (char)s.volume;
        text(b, s.name, 26);
        b += (char)1; // signed
        b += (char)32;
        le32(b, s.length);
        le32(b, s.loopStart);
        le32(b, s.loopEnd);
        le32(b, s.speed);
        le32(b, 0);
        le32(b, 0);
        pointers[i] = b.size();
        le32(b, 0);
        le32(b, 0);
    }

    for (int p = 0; p < patterns; p++)
    {
        const int rows = p == 0 ? 64 : 48;
        Bytes packed;
        for (int row = 0; row < rows; row++)
        {
            for (int ch = 0; ch < kItSampleCount; ch++)
            {
                const int step = row - ch;
                if (step < 0 || step % 8 != 0)
                    continue;
                const int beat = step / 8;
                if (beat % 4 == 3) // the values of the last event again
                {
                    packed += (char)((ch + 1) | 128);
                    packed += (char)0x30;
                    continue;
                }
                packed += (char)((ch + 1) | 128);
                packed += (char)(beat % 4 == 0 ? 3 : 7);
                packed += (char)(48 + beat * 2 + ch + p * 5);
                packed += (char)(ch + 1);
                if (beat % 4 == 1)
                    packed += (char)(beat * 5 + ch); // volume
                else if (beat % 4 == 2)
                    packed += (char)(128 + beat * 8); // panning
            }
            packed += '\0';
        }
        set32(b, offsets + (kItSampleCount * 2 + p) * 4, b.size());
        le16(b, (unsigned)packed.size());
        le16(b, rows);
        le32(b, 0);
        b += packed;
    }

    for (int i = 0; i < kItSampleCount; i++)
    {
        const ItSample& s = kItSamples[i];
        set32(b, pointers[i], b.size());
        for (int n = 0; n < s.length; n++)
        {
            if (s.flags & 2)
                le16(b, (unsigned)saw(n, s.length, s.period, 30000) & 0xffff);
            else
                b += (char)saw(n, s.length, s.period, 120);
        }
    }
    return b;
}

// ----------------------------------------------------------------------------
// Older versions of the Tracker's own files.

const size_t kHeader = 16; // id, type, firmware, version, size
const size_t kSong = 256;
const size_t kName = 32;
const size_t kPath = 224;
const size_t kCrc = 4;

// Where strMtValues ended in each project version: each appended fields (or
// only changed what they mean). Versions 2, 11 and 12 agree with the sizes
// of real files, 1084 and 1572 bytes.
const size_t kProjectValues[] = { 0,    772,  776,  792,  960,  970,  974,  974,  998,
                                  1000, 1005, 1261, 1261, 1261, 1264, 1267, 1788, 1789 };
const int kProjectVersions = sizeof kProjectValues / sizeof kProjectValues[0]; // the current one

void setHeader(Bytes& b, int version, size_t size)
{
    for (int i = 0; i < 4; i++)
        b[8 + i] = (char)version;
    b[12] = (char)(size & 0xff);
    b[13] = (char)(size >> 8);
}

bool makeOld(int version, Bytes& b)
{
    if (b.size() < kHeader || version < 1)
        return false;
    const Bytes id = b.substr(0, 2);

    if (id == "MT")
    {
        const size_t names = kHeader + kSong + 1792;
        if (version >= kProjectVersions || b.size() != names + kName + kPath + kCrc)
            return false;
        const Bytes name = b.substr(names, kName);
        const Bytes path = b.substr(names + kName, kPath);
        Bytes values = b.substr(kHeader + kSong, 1792);
        if (version == 1) // the delay's settings came with version 2
            values.erase(12, 4);
        values.resize((kProjectValues[version] + 3) / 4 * 4);
        b = b.substr(0, kHeader + kSong) + values + name;
        if (version >= 16)
            b += path;
    }
    else if (id == "KS")
    {
        // Steps had no volume and micromove columns.
        const size_t start = 28, steps = 128;
        const size_t track = 1 + steps * 8;
        if (version > 5 || b.size() < start + 8 * track + kCrc)
            return false;
        const size_t tracks = version == 5 ? (b.size() - start - kCrc) / track : 8;
        Bytes old = b.substr(0, start);
        for (size_t t = 0; t < tracks; t++)
        {
            old += b[start + t * track];
            for (size_t s = 0; s < steps; s++)
                old += b.substr(start + t * track + 1 + s * 8, 6);
        }
        b = old;
    }
    else if (id == "TI")
    {
        if (version > 8 || b.size() != kHeader + 372 + kCrc)
            return false;
        b.resize(kHeader + (version < 8 ? 368 : 372));
        const size_t size = b.size() - kHeader; // without header and CRC
        b.append(kCrc, '\0');
        setHeader(b, version, size);
        return true;
    }
    else
        return false;

    b.append(kCrc, '\0'); // not checked when a file is opened
    setHeader(b, version, b.size());
    return true;
}

Bytes plain(const Bytes& b)
{
    if (b.size() < kHeader + 372 + kCrc || b.substr(0, 2) != "TI")
        return b;
    const size_t address = kHeader + 40, crc = kHeader + 372;
    return b.substr(0, address) + b.substr(address + 4, crc - address - 4) + b.substr(crc + kCrc);
}
} // namespace

int main(int argc, char** argv)
{
    const char* what = argc > 1 ? argv[1] : "";
    Bytes b;
    if (argc == 3 && strcmp(what, "mod") == 0)
        return writeFile(argv[2], makeMod()) ? 0 : 1;
    if (argc == 3 && strcmp(what, "it") == 0)
        return writeFile(argv[2], makeIt()) ? 0 : 1;
    if (argc == 4 && strcmp(what, "old") == 0)
    {
        if (readFile(argv[3], b) && makeOld(atoi(argv[2]), b) && writeFile(argv[3], b))
            return 0;
        fprintf(stderr, "test_files: cannot make version %s of %s\n", argv[2], argv[3]);
        return 1;
    }
    if (argc == 3 && strcmp(what, "plain") == 0)
    {
        if (!readFile(argv[2], b))
            return 1;
        b = plain(b);
        return fwrite(b.data(), 1, b.size(), stdout) == b.size() ? 0 : 1;
    }
    fprintf(stderr, "usage: test_files mod|it OUT | old VERSION FILE | plain FILE\n");
    return 2;
}
