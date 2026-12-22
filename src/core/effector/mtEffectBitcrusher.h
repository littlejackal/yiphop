#ifndef EFFECTOR_MTEFFECTBITCRUSHER_H_
#define EFFECTOR_MTEFFECTBITCRUSHER_H_

#include <inttypes.h>
#include "mtEffect.h"

struct strEffectBitcrusherParams
{
    int rate;
    int bits;
};

class mtEffectBitcrusher : public mtEffect
{
  public:
    mtEffectBitcrusher() : processedSamples(0), state(false) {}
  private:
  public:
    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    strEffectBitcrusherParams effectBitcrusherParams;

    uint8_t crushBits;
    uint16_t sampleStep;

    uint32_t length;
    struct ChannelParams
    {
        int16_t* srcAddr;
        int16_t* dstAddr;
    } channelParams[kChannels];

    uint32_t processedSamples;
    bool state;
};

extern mtEffectBitcrusher sampleEditorBitcrusher;

#endif /* EFFECTOR_MTEFFECTBITCRUSHER_H_ */
