#ifndef SOURCE_PROFILER_H_
#define SOURCE_PROFILER_H_
#include <stddef.h>
#include <inttypes.h>
#include "AudioStream.h"
#include "config.h"
#include "stddef.h"
#include <inttypes.h>

class Profiler
{
  public:
    static Profiler* getInstance()
    {
        if (instance == NULL)
        {
            instance = new Profiler;
        }

        return instance;
    }

    struct AudioProcessorUsage
    {
        int minimum;
        int maximum;
        int tempMaximum;
        int average;
        int last;
    };

    void init();

    size_t freeRamBytes();
    size_t maxStackBytes();
    void getAudioProcessingUsageUs(AudioProcessorUsage& usage, bool resetTempMaximum = false);
    void getAudioProcessingUsagePercent(AudioProcessorUsage& usage, bool resetTempMaximum = false);
    void startMeasuringAudio();
    void stopMeasuringAudio();
    void resetMeasuringAudio();

  private:
    static const uint8_t kStackWatermark =
      0xAA; // this value should match the same value from initial code;
    static const float kSamplePeriodUs;
    static const int kMaxAudioUpdateTime = AUDIO_BLOCK_SAMPLES * 1000000 / 44100; // one block, in us
    static Profiler* instance;
    int calculatePercentProcessorUsage(int processorUsageUs);

    uint32_t audioUpdateTimer;
    int lastSampleUs;
    int sumOfSamples;
    int samples;
    int minSampleUs;
    int maxSampleUs;
    int tempMaxSampleUs;
};

#endif /* SOURCE_PROFILER_H_ */
