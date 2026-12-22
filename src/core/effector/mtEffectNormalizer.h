#ifndef EFFECTOR_MTEFFECTNORMALIZER_H_
#define EFFECTOR_MTEFFECTNORMALIZER_H_

#include <inttypes.h>
#include "mtEffect.h"

class mtEffectNormalizer : public mtEffect
{
  public:
    mtEffectNormalizer() : processedSamples(0), state(false) {}
  private:
  public:
    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    int find_max(int16_t* ptr, int len);

    uint32_t length;

    struct ChannelParams
    {
        int16_t* srcAddr;
        int16_t* dstAddr;
        float amp;
    };

    ChannelParams channelParams[kChannels];

    uint32_t processedSamples;

    int norm_level;
    bool state;
};

extern mtEffectNormalizer sampleEditorNormalizer;

#endif /* EFFECTOR_MTEFFECTNORMALIZER_H_ */
