
#ifndef AUDIOENGINE_MASTERENHANCER_MTSURROUNDSOUND_H_
#define AUDIOENGINE_MASTERENHANCER_MTSURROUNDSOUND_H_

#include <inttypes.h>
#include <inttypes.h>

// C++98 stand-in for a scoped enum: Name::value works, and it
// takes the same storage as the enum's underlying type.
struct mtSorroundSoundSelection
{
    enum type
    {
        mono = 2,
        stereo
    };

    mtSorroundSoundSelection() : value_(0) {}
    mtSorroundSoundSelection(type e) : value_(e) {}
    operator type() const { return (type)value_; }

  private:
    int value_;
};

const uint8_t SURROUND_SOUND_WIDTH_MAX = 7;
const uint8_t SURROUND_SOUND_WIDTH_MIN = 0;

const uint8_t SURROUND_SOUND_SELECTION_MAX = (uint8_t)mtSorroundSoundSelection::stereo;
const uint8_t SURROUND_SOUND_SELECTION_MIN = (uint8_t)mtSorroundSoundSelection::mono;

class Sgtl5000;

class mtSurroundSound
{
  public:
    mtSurroundSound() : isDisable(true) {}
  private:
  public:
    void setCodec(Sgtl5000* codec);
    void enable(uint8_t init_width, mtSorroundSoundSelection init_selection);
    void change(uint8_t width, mtSorroundSoundSelection selection);
    void disable();
    bool isEffectDisable();

  private:
    Sgtl5000* codec;
    bool isDisable;
    void constrainChangeParams(uint8_t* width, mtSorroundSoundSelection* selection);
};

#endif /* AUDIOENGINE_MASTERENHANCER_MTSURROUNDSOUND_H_ */
