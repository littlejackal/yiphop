#ifndef AUDIOENGINE_AUDIOOUTPUT_H_
#define AUDIOENGINE_AUDIOOUTPUT_H_

#include <vector>
#include "Audio.h"

class AudioOutput
{
  public:
    enum OutputChannels
    {
        kLeft,
        kRight,
        kChannelsCount
    };

    enum FinalMixInputs
    {
        kStream = 0,
        kSdCardPreview = 1,
        kTestWaveform = 4,
        kMetronomeTick = 5,
        kNesEmulatorSound = 6,
        kFinalMixerSize
    };

    AudioOutput();
    AudioMux* getLimiterSidechainMux(OutputChannels channel);
    AudioEffectLimiter* getLimiter(OutputChannels channel);
    AudioMixer<kFinalMixerSize>* getFinalMixer(OutputChannels channel);
    AudioOutputStream* getStream();

  private:
    AudioMux limiterSidechainMux[kChannelsCount];
    AudioEffectLimiter limiter[kChannelsCount];
    AudioMixer<kFinalMixerSize> finalMixer[kChannelsCount];
    AudioOutputStream outputStream;
    std::vector<AudioConnection*> connections;
};

#endif /* AUDIOENGINE_AUDIOOUTPUT_H_ */
