#include "AudioOutput.h"

AudioOutput::AudioOutput()
{
    const int kLimiterSidechainChannelIdx = 1;

    connections.push_back(new AudioConnection(&limiterSidechainMux[kLeft],
                                              0,
                                              &limiter[kLeft],
                                              kLimiterSidechainChannelIdx));
    connections.push_back(new AudioConnection(&limiterSidechainMux[kRight],
                                              0,
                                              &limiter[kRight],
                                              kLimiterSidechainChannelIdx));

    const int kStreamInputIdx = 0;
    connections.push_back(new AudioConnection(
      &limiter[kLeft], 0, &finalMixer[kLeft], kStreamInputIdx));
    connections.push_back(new AudioConnection(
      &limiter[kRight], 0, &finalMixer[kRight], kStreamInputIdx));

    connections.push_back(new AudioConnection(
      &finalMixer[kLeft], 0, &outputStream, kLeft));
    connections.push_back(new AudioConnection(
      &finalMixer[kRight], 0, &outputStream, kRight));
}

AudioMux* AudioOutput::getLimiterSidechainMux(OutputChannels channel)
{
    return &limiterSidechainMux[channel];
}

AudioEffectLimiter* AudioOutput::getLimiter(OutputChannels channel)
{
    return &limiter[channel];
}

AudioMixer<AudioOutput::kFinalMixerSize>* AudioOutput::getFinalMixer(
  OutputChannels channel)
{
    return &finalMixer[channel];
}

AudioOutputStream* AudioOutput::getStream()
{
    return &outputStream;
}

