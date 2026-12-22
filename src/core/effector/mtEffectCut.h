#ifndef EFFECTOR_MTEFFECTCUT_H_
#define EFFECTOR_MTEFFECTCUT_H_
#include <inttypes.h>
#include "mtEffect.h"

class mtEffectCut : public mtEffect
{
  public:
    mtEffectCut() : processedSamples(0), state(false) {}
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

extern mtEffectCut sampleEditorCut;

#endif /* EFFECTOR_MTEFFECTCUT_H_ */
