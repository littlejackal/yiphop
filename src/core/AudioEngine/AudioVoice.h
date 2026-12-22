#ifndef AUDIOENGINE_AUDIOVOICE_H_
#define AUDIOENGINE_AUDIOVOICE_H_
#include <vector>
#include "Audio.h"

class AudioStereoMirror : public AudioStream
{
  public:
    AudioStereoMirror() : AudioStream(2, inputQueueArray), stereo(false)
    {
    }

    void setStereo(bool stereo) { this->stereo = stereo; }
    bool isStereo() const { return stereo; }
    virtual void update();

  private:
    audio_block_t* inputQueueArray[2];
    bool stereo;
};

class AudioVoice
{
  public:
    enum EnvelopeGeneratorType
    {
        kFilter,
        kWavetablePosition,
        kGranularLength = kWavetablePosition,
        kGranularPosition,
        kPanning,
        kFinetune,
        kEnvelopeGeneratorCount
    };

    enum VoiceChannels
    {
        kLeft,
        kRight,
        kChannelsCount
    };

    AudioVoice();
    void setStereo(bool stereo) { stereoMirror.setStereo(stereo); }
    bool isStereo() const { return stereoMirror.isStereo(); }
    AudioStereoMirror* getStereoMirror() { return &stereoMirror; }
    AudioPlayMemory* getMemoryPlayer(VoiceChannels channel);
    AudioBitDepth* getBitDepth(VoiceChannels channel);
    AudioFilterStateVariable* getFilter(VoiceChannels channel);
    AudioAmplifier* getAmplifier(VoiceChannels channel);
    AudioAmplifier* getPanningAmplifier(VoiceChannels channel);
    AudioAnalyzeRMS* getRMS(VoiceChannels channel);
    envelopeGenerator* getEnvelopeGenerator(EnvelopeGeneratorType type);

  private:
    AudioPlayMemory memoryPlayer[kChannelsCount];
    AudioBitDepth bitDepth[kChannelsCount];
    AudioFilterStateVariable filter[kChannelsCount];
    AudioAmplifier amplifier[kChannelsCount];
    AudioStereoMirror stereoMirror;
    AudioAmplifier panningAmplifier[kChannelsCount];
    AudioAnalyzeRMS rms[kChannelsCount];

    envelopeGenerator envelope[kEnvelopeGeneratorCount];
    std::vector<AudioConnection*> connections;
};

#endif /* AUDIOENGINE_AUDIOVOICE_H_ */
