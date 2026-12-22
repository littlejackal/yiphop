#include "AudioInput.h"

AudioInput::AudioInput()
{
    // recording i2s
    connections.push_back(
      new AudioConnection(&i2sStream, kLeft, &stereoToMono, kLeft));
    connections.push_back(
      new AudioConnection(&i2sStream, kRight, &stereoToMono, kRight));

    connections.push_back(new AudioConnection(
      &stereoToMono, kLeft, &recordingRmsI2s[kLeft], 0));
    connections.push_back(new AudioConnection(
      &stereoToMono, kRight, &recordingRmsI2s[kRight], 0));

    connections.push_back(new AudioConnection(
      &stereoToMono, kLeft, &recordingQueueI2s[kLeft], 0));
    connections.push_back(new AudioConnection(
      &stereoToMono, kRight, &recordingQueueI2s[kRight], 0));

    // live processing i2s
    connections.push_back(new AudioConnection(
      &stereoToMono, kLeft, &streamRms[kLeft], 0));
    connections.push_back(new AudioConnection(
      &stereoToMono, kRight, &streamRms[kRight], 0));

    connections.push_back(
      new AudioConnection(&stereoToMono, kLeft, &gate[kLeft], 0));
    connections.push_back(
      new AudioConnection(&stereoToMono, kRight, &gate[kRight], 0));
}

AudioEffectDynamics* AudioInput::getGate(InputChannels channel)
{
    return &gate[channel];
}

AudioStereoToMono* AudioInput::getStereoToMono()
{
    return &stereoToMono;
}

AudioRecordQueue* AudioInput::getRecordingQueueI2s(int channel)
{
    return &recordingQueueI2s[channel];
}

AudioAnalyzeRMS* AudioInput::getRecordingRmsI2s(int channel)
{
    return &recordingRmsI2s[channel];
}

AudioInputStream* AudioInput::getI2sStream()
{
    return &i2sStream;
}

AudioAnalyzeRMS* AudioInput::getStreamRmsI2s(InputChannels channel)
{
    return &streamRms[channel];
}

