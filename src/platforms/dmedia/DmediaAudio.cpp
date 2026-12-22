// Sound through the IRIX Audio Library (libaudio, dmedia/audio.h): one
// output port, and an input port while the Sample Recorder listens. The
// ports queue 16-bit stereo frames like SDL's queue does, so the main loop
// paces itself the same way: room() is the latency minus what is queued.
//
// AL ports run at the device's rate and do not resample, so open() sets the
// default output (and input) to the Tracker's 44.1 kHz. That changes it for
// every program, as apanel would.
#include "yiphopLog.h"
#include "HostAudio.h"

#include <dmedia/audio.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

namespace
{
const int kChannels = 2;
const int kMaxLatencyMs = 500;

// Sets resource's rate and reports what it runs at (0 if unknown).
double setRate(int resource, double rate)
{
    ALpv pv;
    pv.param = AL_RATE;
    pv.value.ll = alDoubleToFixed(rate);
    if (alSetParams(resource, &pv, 1) < 0)
    {
        return 0;
    }
    pv.param = AL_RATE;
    if (alGetParams(resource, &pv, 1) < 0 || pv.sizeOut < 0)
    {
        return 0;
    }
    return alFixedToDouble(pv.value.ll);
}

ALport openPort(int resource, const char* mode, int queueFrames)
{
    ALconfig config = alNewConfig();
    if (config == 0)
    {
        return 0;
    }
    alSetDevice(config, resource);
    alSetChannels(config, kChannels);
    alSetSampFmt(config, AL_SAMPFMT_TWOSCOMP);
    alSetWidth(config, AL_SAMPLE_16);
    alSetQueueSize(config, queueFrames);
    ALport port = alOpenPort("yiphop", mode, config);
    alFreeConfig(config);
    return port;
}

class DmediaAudio : public HostAudio
{
  public:
    DmediaAudio() : output(0), input(0), sampleRate(0), targetFrames(0), queueFrames(0), primed(false)
    {
    }

    ~DmediaAudio()
    {
        closeInput();
        if (output != 0)
        {
            alClosePort(output);
        }
    }

    bool open(int rate, int latencyMs)
    {
        sampleRate = rate;
        setLatency(latencyMs);
        // The port's queue is fixed when it opens: room for the largest
        // latency and more, so a late pass does not block in write().
        queueFrames = rate * 2 * kMaxLatencyMs / 1000 + 1024;

        double got = setRate(AL_DEFAULT_OUTPUT, rate);
        if (got != rate)
        {
            yiphopLog("yiphop: the audio output runs at %.0f Hz, not %d: sound plays at the wrong speed\n", got, rate);
        }
        output = openPort(AL_DEFAULT_OUTPUT, "w", queueFrames);
        if (output == 0)
        {
            yiphopLog("yiphop: no sound: %s\n", alGetErrorString(oserror()));
            return false;
        }
        return true;
    }

    // AL_GAIN on the default output, both channels: the system level that
    // apanel shows, clamped to what the device offers.
    bool hasSystemGain() const { return true; }

    bool getSystemGainDb(double& db)
    {
        ALfixed gains[16];
        ALpv pv;
        pv.param = AL_GAIN;
        pv.value.ptr = gains;
        pv.sizeIn = 16;
        if (alGetParams(AL_DEFAULT_OUTPUT, &pv, 1) < 0 || pv.sizeOut < 1)
            return false;
        db = gains[0] == AL_NEG_INFINITY ? -1000.0 : alFixedToDouble(gains[0]);
        return true;
    }

    bool setSystemGainDb(double db)
    {
        // Every channel the device has (the Tezro's output has 8), clamped
        // to its range.
        const int kMaxGains = 16;
        int channels = kChannels;
        ALparamInfo info;
        if (alGetParamInfo(AL_DEFAULT_OUTPUT, AL_GAIN, &info) == 0)
        {
            double lo = alFixedToDouble(info.min.ll), hi = alFixedToDouble(info.max.ll);
            if (db < lo)
                db = lo;
            if (db > hi)
                db = hi;
            if (info.maxElems > channels)
                channels = info.maxElems < kMaxGains ? info.maxElems : kMaxGains;
        }
        ALfixed gains[kMaxGains];
        for (int c = 0; c < channels; c++)
            gains[c] = alDoubleToFixed(db);
        ALpv pv;
        pv.param = AL_GAIN;
        pv.value.ptr = gains;
        pv.sizeIn = channels;
        if (alSetParams(AL_DEFAULT_OUTPUT, &pv, 1) < 0)
        {
            yiphopLog("audio: output gain %.1f dB not set (%s)", db, alGetErrorString(oserror()));
            return false;
        }
        if (getenv("YIPHOP_AUDIO_DEBUG") != 0)
            yiphopLog("audio: output gain %.1f dB", db);
        return true;
    }

    void setLatency(int latencyMs)
    {
        if (latencyMs > kMaxLatencyMs)
        {
            latencyMs = kMaxLatencyMs;
        }
        targetFrames = (int)((long long)sampleRate * latencyMs / 1000);
    }

    int room()
    {
        int queued = alGetFilled(output);
        return queued >= targetFrames ? 0 : targetFrames - queued;
    }

    void write(const int16_t* interleaved, int frames)
    {
        alWriteFrames(output, (void*)interleaved, frames);
    }

    bool openInput()
    {
        if (input != 0)
        {
            return true;
        }
        double got = setRate(AL_DEFAULT_INPUT, sampleRate);
        if (got != sampleRate)
        {
            yiphopLog("yiphop: the audio input runs at %.0f Hz, not %d\n", got, sampleRate);
        }
        input = openPort(AL_DEFAULT_INPUT, "r", queueFrames * 2);
        if (input == 0)
        {
            yiphopLog("yiphop: no audio input: %s\n", alGetErrorString(oserror()));
            return false;
        }
        primed = false;
        return true;
    }

    void closeInput()
    {
        if (input != 0)
        {
            alClosePort(input);
            input = 0;
        }
    }

    // As SdlAudio::readInput: start with the latency buffered, return false
    // (silence) when input runs dry, drop input that runs far ahead.
    bool readInput(int16_t* interleaved, int frames)
    {
        if (input == 0)
        {
            return false;
        }
        int queued = alGetFilled(input);
        if (!primed)
        {
            if (queued < targetFrames)
            {
                return false;
            }
            primed = true;
        }
        if (queued < frames)
        {
            primed = false;
            return false;
        }
        if (queued > 3 * targetFrames)
        {
            alDiscardFrames(input, queued - targetFrames);
        }
        alReadFrames(input, interleaved, frames);
        return true;
    }

  private:
    ALport output;
    ALport input;
    int sampleRate;
    int targetFrames;
    int queueFrames;
    bool primed;
};
} // namespace

HostAudio* createDmediaAudio()
{
    return new DmediaAudio();
}
