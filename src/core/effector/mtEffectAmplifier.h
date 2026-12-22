#ifndef EFFECTOR_MTEFFECTAMPLIFIER_H_
#define EFFECTOR_MTEFFECTAMPLIFIER_H_

#include <inttypes.h>
#include "mtEffect.h"

class mtEffectAmplifier : public mtEffect
{
  public:
    mtEffectAmplifier() : processedSamples(0), state(false) {}
  private:
  public:
    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    uint32_t length;
    float amp;
    uint32_t processedSamples;
    bool state;

    struct ChannelParams
    {
        int16_t* srcAddr;
        int16_t* dstAddr;
    } channelParams[kChannels];
};

extern mtEffectAmplifier sampleEditorAmplifier;

#endif /* EFFECTOR_MTEFFECTAMPLIFIER_H_ */
