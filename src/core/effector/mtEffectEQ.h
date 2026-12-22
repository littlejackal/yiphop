#ifndef EFFECTOR_MTEFFECTEQ_H_
#define EFFECTOR_MTEFFECTEQ_H_

#include <inttypes.h>
#include "AudioStream.h"
#include "mtEffect.h"

/*
 * Equalizer effect.
 * Level values need to be provided in range of +-12 dB
 */
class mtEffectEQ : public mtEffect
{
  public:
    mtEffectEQ()
      : freqLow(10.0f),
        freqMid(200.0f),
        freqHigh(12000.0f),
        qLow(1.0f),
        qMid(1.0f),
        qHigh(1.0f),
        processedSamples(0),
        state(false)
    {
    }
  private:
  public:
    static const float qOffsetMax;
    static const float frequencyMax;

    enum Params
    {
        LEVEL_LOW,
        FREQ_LOW,
        Q_LOW,
        LEVEL_MID,
        FREQ_MID,
        Q_MID,
        LEVEL_HIGH,
        FREQ_HIGH,
        Q_HIGH
    };

    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

  private:
    float calculateBandwidth(float freq, float q);
    struct EqContext
    {
        float gain;
        float z1, z2, sr;
        float c, d;
    };

    float levelLow;
    float levelMid;
    float levelHigh;
    float freqLow;
    float freqMid;
    float freqHigh;
    float qLow;
    float qMid;
    float qHigh;
    float bwLow;
    float bwMid;
    float bwHigh;

    struct ChannelParams
    {
        int16_t* srcAddr;
        int16_t* dstAddr;
        EqContext ctxLow;
        EqContext ctxMid;
        EqContext ctxHigh;
    };

    ChannelParams channelParams[kChannels];

    uint32_t length;

    uint32_t processedSamples;
    bool state;

    float computeSample(EqContext* p, float in);
    void initContext(EqContext* ctx, float freq, float bandwidth, float gain);
};

extern mtEffectEQ sampleEditorEQ;

#endif /* EFFECTOR_MTEFFECTEQ_H_ */
