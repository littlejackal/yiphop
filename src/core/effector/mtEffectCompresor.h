#ifndef EFFECTOR_MTEFFECTCOMPRESOR_H_
#define EFFECTOR_MTEFFECTCOMPRESOR_H_

#include <inttypes.h>
#include "mtEffect.h"

class mtEffectCompresor : public mtEffect
{
  public:
    mtEffectCompresor() : processedSamples(0), state(false) {}
  private:
  public:
    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    static const int kProcessingBlockLength = 8192;

    struct strCompresorParams
    {
        int threshold;
        float ratio;
        int attack;
        int release;
    } interfaceParams;

    struct ChannelParams
    {
        float inputRms;
        float filteredLinearGain;
        float logarythmicInput;
        float logarythmicGain;
        float linearGain;
        float filterCoeff;
        int16_t* srcAddr;
        int16_t* dstAddr;
    } channelParams[kChannels];

    float compressorThreshold;
    float compressorSlope;
    float attackCoeff;
    float releaseCoeff;
    float timeAverageCoeff;

    uint32_t length;

    uint32_t processedSamples;
    bool state;
};

extern mtEffectCompresor sampleEditorCompresor;

#endif /* EFFECTOR_MTEFFECTCOMPRESOR_H_ */
