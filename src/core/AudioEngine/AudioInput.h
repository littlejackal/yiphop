#ifndef AUDIOENGINE_AUDIOINPUT_H_
#define AUDIOENGINE_AUDIOINPUT_H_

#include <vector>
#include "Audio.h"

class AudioInput
{
  public:
    enum InputChannels
    {
        kLeft,
        kRight,
        kChannelsCount
    };

    AudioInput();
    AudioEffectDynamics* getGate(InputChannels channel);
    AudioStereoToMono* getStereoToMono();
    AudioRecordQueue* getRecordingQueueI2s(int channel);
    AudioAnalyzeRMS* getRecordingRmsI2s(int channel);
    AudioInputStream* getI2sStream();
    AudioAnalyzeRMS* getStreamRmsI2s(InputChannels channel);

  private:
    AudioInputStream i2sStream;
    AudioRecordQueue recordingQueueI2s[kChannelsCount];
    AudioAnalyzeRMS recordingRmsI2s[kChannelsCount];

    // live stream has the setting to pick one of the stereo channels, so it's better to use
    // AudioStereoToMono instead of mixer
    AudioStereoToMono stereoToMono;
    AudioEffectDynamics gate[kChannelsCount];
    AudioAnalyzeRMS streamRms[kChannelsCount];

    std::vector<AudioConnection*> connections;
};

#endif /* AUDIOENGINE_AUDIOINPUT_H_ */
