#ifndef AUDIOENGINE_MASTERENHANCER_MTFIVEBANDSGRAPHICEQUALIZER_H_
#define AUDIOENGINE_MASTERENHANCER_MTFIVEBANDSGRAPHICEQUALIZER_H_

#include <inttypes.h>
#include <inttypes.h>

/*
It is implemented by five parallel, second order biquad filters
with fixed frequencies of 115Hz, 330Hz, 990Hz, 3kHz, and 9.9kHz.
Each band has a range of adjustment from 1.00 (+12dB) to -1.00 (-11.75dB).
*/

const float BAND_ADJUSTMENT_MAX = 1.0f;
const float BAND_ADJUSTMENT_MIN = -1.0f;
const float BAND_ADJUSTMENT_DEFAULT = 0.0f;

const uint8_t BANDS_NUMBER = 5;

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct mtGraphicEqBands
{
    enum type
    {
        freq115Hz,
        freq330Hz,
        freq990Hz,
        freq3000Hz,
        freq9900Hz
    };

    mtGraphicEqBands() : value_(0) {}
    mtGraphicEqBands(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

class Sgtl5000;

class mtFiveBandsGraphicEqualizer
{
  public:
    void setCodec(Sgtl5000* codec);

    void enable(float* bandsAdjustments);
    void change(float* bandsAdjustments);
    void disable();

  private:
    void constrainParams(float* bandsAdjustments);

    Sgtl5000* codec;
};

#endif /* AUDIOENGINE_MASTERENHANCER_MTFIVEBANDSGRAPHICEQUALIZER_H_ */
