#ifndef LIBS_AUDIO_EFFECT_BITDEPTH_H_
#define LIBS_AUDIO_EFFECT_BITDEPTH_H_
#include <inttypes.h>
#include "AudioStream.h"

class AudioBitDepth : public AudioStream
{
  public:
    AudioBitDepth(void) : AudioStream(1, &inputQueueArray), bitDepth(16), bitCrusherMask(0)
    {
    }
    virtual void update(void);
    void setBitDepth(uint8_t val);

  private:
    uint8_t bitDepth;
    uint32_t bitCrusherMask;
    audio_block_t* inputQueueArray;
};

#endif /* LIBS_AUDIO_EFFECT_BITDEPTH_H_ */
