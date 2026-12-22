#ifndef AUDIOENGINE_MIXERANDFXS_H_
#define AUDIOENGINE_MIXERANDFXS_H_
#include <vector>
#include "Audio.h"

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct MixerAndFxChannelType
{
    enum type
    {
        kLeft,
        kRight,
        kChannelCount
    };

    MixerAndFxChannelType() : value_(0) {}
    MixerAndFxChannelType(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

template<int voicesCount>
class MixerAndFxs
{
  public:
    enum FxType
    {
        kDelay,
        kReverb,
        kFxCount
    };

    enum TrackAndFxsChannels
    {
        kDryMixChannel,
        kDelayChannel,
        kReverbChannel,
        kInputChannel
    };

    static const int kExternalInputsCount = 1;
    static const int kFirstSynthSendInput = 2 * kExternalInputsCount + 2 * voicesCount;
    static const int kSendsInputsCount = kFirstSynthSendInput + kSynthParts;
    static const int kTrackMixerOutputsCount = 1;
    static const int kTrackAndSendsMixerInputs =
      kTrackMixerOutputsCount + kExternalInputsCount + kFxCount;
    static const int kTracksAndSynthVoices = voicesCount + kSynthParts;

    MixerAndFxs();
    AudioMixer<kSendsInputsCount>* getPreFxMixer(FxType type);
    AudioMixer<kTracksAndSynthVoices>* getTracksMixer(MixerAndFxChannelType channel);
    AudioMixer<kTrackAndSendsMixerInputs>* getTracksAndSendsMixer(MixerAndFxChannelType channel);
    AudioEffectShortDelay* getDelay();
    AudioEffectPolyverb* getPolyverb();
    AudioAnalyzeRMS* getDelayRMS(MixerAndFxChannelType channel);
    AudioAnalyzeRMS* getPolyverbRMS(MixerAndFxChannelType channel);
    AudioAnalyzeRMS* getDryMixRMS(MixerAndFxChannelType channel);

  private:
    AudioMixer<kSendsInputsCount> preFxMixer[kFxCount];
    AudioMixer<kTracksAndSynthVoices>
      tracksAndSynthMixer[(int)MixerAndFxChannelType::kChannelCount];
    AudioMixer<kTrackAndSendsMixerInputs>
      tracksAndSendsMixer[(int)MixerAndFxChannelType::kChannelCount];

    AudioAnalyzeRMS delayRMS[(int)MixerAndFxChannelType::kChannelCount];
    AudioAnalyzeRMS polyverbRMS[(int)MixerAndFxChannelType::kChannelCount];
    AudioAnalyzeRMS dryMixRMS[(int)MixerAndFxChannelType::kChannelCount];

    AudioEffectShortDelay shortDelay;
    AudioEffectPolyverb polyverb;

    std::vector<AudioConnection*> connections;
};

#endif /* AUDIOENGINE_MIXERANDFXS_H_ */
