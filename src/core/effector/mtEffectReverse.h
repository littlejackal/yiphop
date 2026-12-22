#ifndef EFFECTOR_MTEFFECTREVERSE_H_
#define EFFECTOR_MTEFFECTREVERSE_H_

#include <inttypes.h>
#include "mtEffect.h"

class mtEffectReverse : public mtEffect
{
  public:
    mtEffectReverse() : processedSamples(0), state(false) {}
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
    };

    ChannelParams channelParams[kChannels];
    uint32_t processedSamples;
    bool state;
};

extern mtEffectReverse sampleEditorReverse;

#endif /* EFFECTOR_MTEFFECTREVERSE_H_ */
