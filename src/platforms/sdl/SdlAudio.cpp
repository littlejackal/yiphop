// Sound through SDL2's audio queue (SDL_QueueAudio): no callback, so the
// audio engine runs on yiphop's own audio thread (HostAudioThread), or the
// main loop without it. SDL2 API only (the queue needs 2.0.4, input 2.0.5).

#include "yiphopLog.h"
#include "HostAudio.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

namespace
{
class SdlAudio : public HostAudio
{
  public:
    SdlAudio()
        : device(0), capture(0), sampleRate(0), targetBytes(0), primed(false), debug(false),
          debugBlocks(0), debugPeak(0), debugMisses(0), silentBlocks(0), warnedSilent(false)
    {
    }

    ~SdlAudio()
    {
        closeInput();
        if (device != 0)
            SDL_CloseAudioDevice(device);
    }

    bool open(int sampleRate, int latencyMs)
    {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        {
            yiphopLog("yiphop: no sound: %s\n", SDL_GetError());
            return false;
        }

        SDL_AudioSpec want, have;
        SDL_zero(want);
        want.freq = sampleRate;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 256;
        want.callback = NULL;
        device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (device == 0)
        {
            yiphopLog("yiphop: no sound: %s\n", SDL_GetError());
            return false;
        }
        this->sampleRate = sampleRate;
        setLatency(latencyMs);
        SDL_PauseAudioDevice(device, 0);
        return true;
    }

    void setLatency(int latencyMs)
    {
        targetBytes = (Uint32)((int64_t)sampleRate * latencyMs / 1000) * 4;
    }

    int room()
    {
        Uint32 queued = SDL_GetQueuedAudioSize(device);
        return queued >= targetBytes ? 0 : (int)((targetBytes - queued) / 4);
    }

    void write(const int16_t* interleaved, int frames)
    {
        SDL_QueueAudio(device, interleaved, (Uint32)frames * 4);
    }

    bool openInput()
    {
        if (capture != 0)
            return true;
        SDL_AudioSpec want, have;
        SDL_zero(want);
        want.freq = sampleRate;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 256;
        want.callback = NULL;
        capture = SDL_OpenAudioDevice(NULL, 1, &want, &have, 0);
        if (capture == 0)
        {
            yiphopLog("yiphop: no audio input: %s\n", SDL_GetError());
            return false;
        }
        primed = false;
        debug = getenv("YIPHOP_AUDIO_DEBUG") != 0;
        debugBlocks = 0;
        debugPeak = 0;
        debugMisses = 0;
        silentBlocks = 0;
        warnedSilent = false;
        if (debug)
        {
            yiphopLog("yiphop: audio input open: the default input, %d Hz, %d ch, format 0x%x\n",
                    have.freq,
                    have.channels,
                    (unsigned)have.format);
        }
        SDL_PauseAudioDevice(capture, 0);
        return true;
    }

    void closeInput()
    {
        if (capture != 0)
        {
            SDL_CloseAudioDevice(capture);
            capture = 0;
        }
    }

    bool readInput(int16_t* interleaved, int frames)
    {
        if (capture == 0)
            return false;
        Uint32 queued = SDL_GetQueuedAudioSize(capture);
        if (debug && ++debugBlocks % 344 == 0)
        {
            // About once a second: how much input is waiting, how loud it was.
            yiphopLog("yiphop: audio input: %u bytes queued, peak %d, %d blocks short\n",
                    (unsigned)queued,
                    debugPeak,
                    debugMisses);
            debugPeak = 0;
            debugMisses = 0;
        }
        Uint32 want = (Uint32)frames * 4;
        // Start (and restart after running dry) only with the latency
        // buffered, so the two device clocks can drift a little either way.
        if (!primed)
        {
            if (queued < targetBytes)
            {
                debugMisses++;
                return false;
            }
            primed = true;
        }
        if (queued < want)
        {
            primed = false;
            debugMisses++;
            return false;
        }
        // Input running ahead of the output: drop the excess.
        while (queued > 3 * targetBytes)
        {
            Uint8 scratch[4096];
            Uint32 drop = queued - targetBytes;
            if (drop > sizeof(scratch))
                drop = sizeof(scratch);
            drop &= ~3u;
            if (SDL_DequeueAudio(capture, scratch, drop) == 0)
                break;
            queued = SDL_GetQueuedAudioSize(capture);
        }
        bool got = SDL_DequeueAudio(capture, interleaved, want) == want;
        if (got)
        {
            int peak = 0;
            for (int i = 0; i < frames * 2; i++)
            {
                int v = interleaved[i] < 0 ? -interleaved[i] : interleaved[i];
                if (v > peak)
                    peak = v;
            }
            if (peak > debugPeak)
                debugPeak = peak;
            // A real input is never exactly zero for long; macOS gives an app
            // without microphone access zeros, without asking or an indicator.
            silentBlocks = peak == 0 ? silentBlocks + 1 : 0;
            if (silentBlocks == 3 * 344 && !warnedSilent)
            {
                warnedSilent = true;
                yiphopLog("yiphop: the audio input is silent. If macOS denies the microphone to the "
                        "app yiphop runs from, allow it in System Settings > Privacy & Security > "
                        "Microphone, or run yiphop from Terminal.app\n");
            }
        }
        return got;
    }

  private:
    SDL_AudioDeviceID device;
    SDL_AudioDeviceID capture;
    int sampleRate;
    Uint32 targetBytes;
    bool primed;
    bool debug; // YIPHOP_AUDIO_DEBUG=1
    int debugBlocks, debugPeak, debugMisses;
    int silentBlocks;
    bool warnedSilent;
};
} // namespace

HostAudio* createSdlAudio()
{
    return new SdlAudio();
}
