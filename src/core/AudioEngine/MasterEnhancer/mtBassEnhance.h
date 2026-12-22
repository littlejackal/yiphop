#ifndef AUDIOENGINE_MASTERENHANCER_MTBASSENHANCE_H_
#define AUDIOENGINE_MASTERENHANCER_MTBASSENHANCE_H_

#include <inttypes.h>
#include <inttypes.h>

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct mtBassEnhanceCutoffEnable
{
    enum type
    {
        enable,
        disable
    };

    mtBassEnhanceCutoffEnable() : value_(0) {}
    mtBassEnhanceCutoffEnable(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct mtBassEnhanceCutoffFrequency
{
    enum type
    {
        freq80Hz,
        freq100Hz,
        freq125Hz,
        freq150Hz,
        freq175Hz,
        freq200Hz,
        freq225Hz
    };

    mtBassEnhanceCutoffFrequency() : value_(0) {}
    mtBassEnhanceCutoffFrequency(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

const float BASS_ENHANCE_INPUT_LEVEL_MAX = 1.0f;
const float BASS_ENHANCE_INPUT_LEVEL_MIN = 0.0f;

const float BASS_ENHANCE_BASS_LEVEL_MAX = 1.0f;
const float BASS_ENHANCE_BASS_LEVEL_MIN = 0.0f;

const uint8_t BASS_ENHANCE_CUTOFF_ENABLE_MAX = (uint8_t)mtBassEnhanceCutoffEnable::disable;
const uint8_t BASS_ENHANCE_CUTOFF_ENABLE_MIN = (uint8_t)mtBassEnhanceCutoffEnable::enable;

const uint8_t BASS_ENHANCE_CUTOFF_FREQUENCY_MAX =
  (uint8_t)mtBassEnhanceCutoffFrequency::freq225Hz;
const uint8_t BASS_ENHANCE_CUTOFF_FREQUENCY_MIN =
  (uint8_t)mtBassEnhanceCutoffFrequency::freq80Hz;

class Sgtl5000;

class mtBassEnhance
{
  public:
    void setCodec(Sgtl5000* codec);

    void enable(float initInputEnhanceLevel,
                float initBassEnhanceLevel,
                mtBassEnhanceCutoffEnable initCutoffEnable,
                mtBassEnhanceCutoffFrequency initCutoffFreq);
    void change(float inputEnhanceLevel,
                float bassEnhanceLevel,
                mtBassEnhanceCutoffEnable cutoffEnable,
                mtBassEnhanceCutoffFrequency cutoffFreq);
    void disable();

  private:
    void constrainChangeParams(float* inputEnhanceLevel,
                               float* bassEnhanceLevel,
                               mtBassEnhanceCutoffEnable* cutoffEnable,
                               mtBassEnhanceCutoffFrequency* cutoffFreq);
    Sgtl5000* codec;
};

#endif /* AUDIOENGINE_MASTERENHANCER_MTBASSENHANCE_H_ */
