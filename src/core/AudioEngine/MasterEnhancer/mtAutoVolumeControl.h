#ifndef AUDIOENGINE_MASTERENHANCER_MTAUTOVOLUMECONTROL_H_
#define AUDIOENGINE_MASTERENHANCER_MTAUTOVOLUMECONTROL_H_

#include <inttypes.h>
#include <inttypes.h>

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct autoVolumeMaxExpanderGain
{
    enum type
    {
        gain0dB,
        gain6dB,
        gain12dB
    };

    autoVolumeMaxExpanderGain() : value_(0) {}
    autoVolumeMaxExpanderGain(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct autoVolumeCompressorResponseTime
{
    enum type
    {
        time0ms,
        time25ms,
        time50ms,
        time100ms
    };

    autoVolumeCompressorResponseTime() : value_(0) {}
    autoVolumeCompressorResponseTime(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct autoVolumeLimiterType
{
    enum type
    {
        compressor,
        hardLimiter
    };

    autoVolumeLimiterType() : value_(0) {}
    autoVolumeLimiterType(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

const uint8_t AUTO_VOLUME_GAIN_EXPANDER_MAX = (uint8_t)autoVolumeMaxExpanderGain::gain12dB;
const uint8_t AUTO_VOLUME_GAIN_EXPANDER_MIN = (uint8_t)autoVolumeMaxExpanderGain::gain0dB;

const uint8_t AUTO_VOLUME_COMPRESSOR_RESPONSE_TIME_MAX =
  (uint8_t)autoVolumeCompressorResponseTime::time100ms;
const uint8_t AUTO_VOLUME_COMPRESSOR_RESPONSE_TIME_MIN =
  (uint8_t)autoVolumeCompressorResponseTime::time0ms;

const uint8_t AUTO_VOLUME_LIMITER_TYPE_MAX = (uint8_t)autoVolumeLimiterType::hardLimiter;
const uint8_t AUTO_VOLUME_LIMITER_TYPE_MIN = (uint8_t)autoVolumeLimiterType::compressor;

const float AUTO_VOLUME_TRESHOLD_MAX = 0.0f;
const float AUTO_VOLUME_TRESHOLD_MIN = -96.0f;

const float AUTO_VOLUME_ATTACK_MAX = 32.0f;
const float AUTO_VOLUME_ATTACK_MIN = 2.0f;

const float AUTO_VOLUME_DECAY_MAX = 32.0f;
const float AUTO_VOLUME_DECAY_MIN = 2.0f;

class Sgtl5000;

class mtAutoVolumeControl
{
  public:
    void enable(autoVolumeMaxExpanderGain maxExpanderGain,
                autoVolumeCompressorResponseTime responseTime,
                autoVolumeLimiterType limiterType,
                float threshold,
                float attack,
                float decay);
    void change(autoVolumeMaxExpanderGain maxExpanderGain,
                autoVolumeCompressorResponseTime responseTime,
                autoVolumeLimiterType limiterType,
                float threshold,
                float attack,
                float decay);
    void disable();

    void setCodec(Sgtl5000* codec);

  private:
    void constrainParams(autoVolumeMaxExpanderGain* maxExpanderGain,
                         autoVolumeCompressorResponseTime* responseTime,
                         autoVolumeLimiterType* limiterType,
                         float* threshold,
                         float* attack,
                         float* decay);

    Sgtl5000* codec;
};

#endif /* AUDIOENGINE_MASTERENHANCER_MTAUTOVOLUMECONTROL_H_ */
