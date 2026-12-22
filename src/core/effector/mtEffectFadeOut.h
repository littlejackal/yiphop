#ifndef EFFECTOR_MTEFFECTFADEOUT_H_
#define EFFECTOR_MTEFFECTFADEOUT_H_

#include <inttypes.h>
#include "mtEffect.h"

class mtEffectFadeOut : public mtEffect
{
  public:
    mtEffectFadeOut() : processedSamples(0), state(false) {}
  private:
  public:
    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    uint32_t length;

    struct ChannelParams
    {
        int16_t* srcAddr;
        int16_t* dstAddr;
        float decreaseVolumePerSampel;
        float volumeMultiplier;
    };

    ChannelParams channelParams[kChannels];

    uint32_t processedSamples;
    bool state;
};

extern mtEffectFadeOut sampleEditorFadeOut;

#endif /* EFFECTOR_MTEFFECTREVERSE_H_ */
