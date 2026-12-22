#ifndef play_sd_wav_h_
#define play_sd_wav_h_

#include <stddef.h>
#include <inttypes.h>
#include "AudioStream.h"
#include "wavHeaderReader.h"

const uint16_t MAX_16BIT_ = 65535;

class SdStream;

#define MONO_STREAM

class AudioPlaySdWav : public AudioStream
{
  public:
    AudioPlaySdWav(void) : AudioStream(0, NULL), fileType(0), currentPosition(0), endPosition(0)
    {
        begin();
    }

    void begin(void);
    void setSdStream(SdStream* sdStream);
    // bool play(const char *filename);
    bool play(const char* filename, uint16_t from = 0, uint16_t to = MAX_16BIT_);
    void stop(void);
    virtual void update(void);

  private:
    static const int kOutputChannels = 2;
    static const int kCommonChannelIdx = 0;
#ifdef MONO_STREAM
    static const int kMaxChannels = 1;
#else
    static const int kMaxChannels = 2;
#endif
    SdStream* sdStream;
    strWavFileHeader wavHeader;
    uint8_t fileType;

    uint32_t currentPosition;
    uint32_t endPosition;
    audio_block_t* block[kMaxChannels];
    // buffer one block of data, larger to hold data before resampling to target sample rate
    // 128 samples (in update) * 32 bits per sample * 2 channels * max rate / target rate
    uint8_t buffer[(128 * 4 * 2 * 96000 / 44100) + 1];
    uint16_t buffer_length;
    uint8_t state;
#ifdef MONO_STREAM
    uint32_t convertAudioData(int16_t* outPtr, uint32_t outputSamples);
#else
    uint32_t convertAudioData(int16_t* outPtr[kMaxChannels], uint32_t outputSamples);
#endif
    int16_t getInputSample(int sampleIdx, uint32_t bytesPerSample, int channel = 0);
};

#endif
