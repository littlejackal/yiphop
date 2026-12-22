#ifndef EFFECTOR_MTEFFECTOVERDRIVE_H_
#define EFFECTOR_MTEFFECTOVERDRIVE_H_

#include <inttypes.h>
#include "mtEffect.h"

class mtEffectOverdrive : public mtEffect
{
  public:
    mtEffectOverdrive() : processedSamples(0), state(false) {}
  private:
  public:
    enum Params
    {
        GAIN,
        TYPE
    };
    enum Types
    {
        QUADRATIC,
        EXPONENTIAL,
        RECIPROCAL
    };

    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    float gain;
    int type;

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

extern mtEffectOverdrive sampleEditorOverdrive;

#endif /* EFFECTOR_MTEFFECTOVERDRIVE_H_ */
