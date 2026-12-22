#ifndef EFFECTOR_MTEFFECTLIMITER_H_
#define EFFECTOR_MTEFFECTLIMITER_H_

#include <inttypes.h>
#include "mtEffect.h"

class mtEffectLimiter : public mtEffect
{
  public:
    mtEffectLimiter() : timeAverageCoeff(0.002f), processedSamples(0), state(false) {}
  private:
  public:
    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    uint16_t threshold;
    float attackCoeff;
    float releaseCoeff;
    float timeAverageCoeff;

    struct ChannelParams
    {
        ChannelParams() : g(1.0) {}

        float g;
        uint16_t xpeak;
        uint16_t a;
        float coeff;
        float f;
        int16_t* srcAddr;
        int16_t* dstAddr;
    };

    ChannelParams channelParams[kChannels];

    uint32_t length;
    uint32_t processedSamples;
    bool state;
};

extern mtEffectLimiter sampleEditorLimiter;

#endif /* EFFECTOR_MTEFFECTLIMITER_H_ */
