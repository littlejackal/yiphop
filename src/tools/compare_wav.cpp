// Compares a WAV exported by a real Tracker with yiphop's render of the same
// song or track (docs/TRACKER-REFERENCES.md).
//
//   compare_wav TRACKER.wav YIPHOP.wav
//
// Prints both formats and lengths, where the sound starts in each, then lines
// the two up (searching +-64 frames around the onsets for the smallest
// difference) and prints both levels, how far the difference lies below the
// signal (a null test: higher is closer, identical files say so) and the
// largest sample difference. 16-bit PCM only; stereo files are compared on
// the left channel. Plain C++98: builds on every target, IRIX included.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

struct Wav
{
    unsigned format, channels, rate, byteRate, blockAlign, bits;
    std::vector<short> left; // the first channel
    size_t frames;
};

static unsigned le16(const unsigned char* p) { return p[0] | (p[1] << 8); }
static unsigned long le32(const unsigned char* p)
{
    return p[0] | (p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static void fail(const char* path, const char* why)
{
    fprintf(stderr, "compare_wav: %s: %s\n", path, why);
    exit(1);
}

static void readWav(const char* path, Wav& w)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        fail(path, "cannot open");
    std::vector<unsigned char> b;
    unsigned char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        b.insert(b.end(), buf, buf + n);
    fclose(f);
    if (b.size() < 12 || memcmp(&b[0], "RIFF", 4) != 0 || memcmp(&b[8], "WAVE", 4) != 0)
        fail(path, "not a WAV file");

    bool haveFmt = false;
    size_t dataAt = 0, dataLen = 0;
    bool haveData = false;
    size_t i = 12;
    while (i + 8 <= b.size())
    {
        unsigned long len = le32(&b[i + 4]);
        if (memcmp(&b[i], "fmt ", 4) == 0 && i + 8 + 16 <= b.size())
        {
            const unsigned char* p = &b[i + 8];
            w.format = le16(p);
            w.channels = le16(p + 2);
            w.rate = (unsigned)le32(p + 4);
            w.byteRate = (unsigned)le32(p + 8);
            w.blockAlign = le16(p + 12);
            w.bits = le16(p + 14);
            haveFmt = true;
        }
        else if (memcmp(&b[i], "data", 4) == 0)
        {
            dataAt = i + 8;
            dataLen = len;
            if (dataAt + dataLen > b.size())
                dataLen = b.size() - dataAt;
            haveData = true;
        }
        i += 8 + len + (len & 1);
    }
    if (!haveFmt || !haveData)
        fail(path, "no fmt or data chunk");
    if (w.format != 1 || w.bits != 16 || w.channels == 0)
        fail(path, "not 16-bit PCM");

    w.frames = dataLen / 2 / w.channels;
    w.left.resize(w.frames);
    for (size_t k = 0; k < w.frames; k++)
        w.left[k] = (short)le16(&b[dataAt + k * 2 * w.channels]);
}

static long onset(const std::vector<short>& a)
{
    for (size_t i = 0; i < a.size(); i++)
        if (a[i] > 64 || a[i] < -64)
            return (long)i;
    return -1;
}

static double db(double x) { return x > 0 ? 20 * log10(x) : -999; }

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "usage: compare_wav TRACKER.wav YIPHOP.wav\n");
        return 2;
    }
    Wav t, y;
    readWav(argv[1], t);
    readWav(argv[2], y);
    printf("format tracker=(%u, %u, %u, %u, %u, %u) yiphop=(%u, %u, %u, %u, %u, %u)\n",
           t.format, t.channels, t.rate, t.byteRate, t.blockAlign, t.bits,
           y.format, y.channels, y.rate, y.byteRate, y.blockAlign, y.bits);
    long lt = (long)t.frames, ly = (long)y.frames;
    printf("length tracker=%ld yiphop=%ld frames (%+ld, %.3fs vs %.3fs)\n", lt, ly, ly - lt,
           (double)lt / t.rate, (double)ly / y.rate);
    const std::vector<short>& mt = t.left;
    const std::vector<short>& my = y.left;
    long ot = onset(mt), oy = onset(my);
    long off = oy - ot;
    printf("first sound tracker=%ld yiphop=%ld -> offset %+ld frames\n", ot, oy, off);

    // The best offset near that: least difference energy over 2 s from the
    // onset, every fourth frame.
    long base = ot > 0 ? ot : 0;
    long width = lt - base - 200;
    if (width > 88200)
        width = 88200;
    double best = -1;
    long bestOff = off;
    for (long d = off - 64; d <= off + 64; d++)
    {
        double s = 0;
        for (long i = base; i < base + width; i += 4)
        {
            long j = i + d;
            if (j >= 0 && j < ly)
            {
                double e = (double)mt[i] - my[j];
                s += e * e;
            }
        }
        if (best < 0 || s < best)
        {
            best = s;
            bestOff = d;
        }
    }
    off = bestOff;

    long n = off >= 0 ? (lt < ly - off ? lt : ly - off) : (lt + off < ly ? lt + off : ly);
    long from = off < 0 ? -off : 0;
    double st = 0, se = 0, sy = 0;
    long peak = 0;
    for (long i = from; i < n; i++)
    {
        double a = mt[i];
        long e = (long)mt[i] - my[i + off];
        st += a * a;
        se += (double)e * e;
        if (labs(e) > peak)
            peak = labs(e);
    }
    for (long i = 0; i < ly; i++)
        sy += (double)my[i] * my[i];
    long m = n - from;
    if (m < 1)
        m = 1;
    char snr[64];
    if (se == 0)
        strcpy(snr, "identical");
    else
        sprintf(snr, "%.1f dB below signal (SNR)", db(sqrt(st / se)));
    printf("aligned offset %+ld: level tracker %.1f dB yiphop %.1f dB, difference %s, peak diff %ld\n",
           off, db(sqrt(st / m) / 32768), db(sqrt(sy / (ly > 0 ? ly : 1)) / 32768), snr, peak);
    return 0;
}
