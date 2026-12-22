// Copyright 2020 Wojciech Jakóbczyk (jakobczyk.woj@gmail.com)

#include <inttypes.h>
#include "AudioStream.h"
#include "cpp98.h"

#include "reverb.h"

class AudioEffectPolyverb : public AudioStream
{
  public:
    AudioEffectPolyverb();
    ~AudioEffectPolyverb();
    virtual void update(void);

  private:
    // Writable block for in-place processing; takes ownership of ro.
    audio_block_t* toWritable(audio_block_t*& ro);

  public:

    // Reset/clear buffers
    void reset();

    // Does reverb still produce sound
    bool isActive();

    // Set threshold of activity check (sample value)
    void setActiveThreshold(float threshold);

    // Wet/dry ratio, 1.0 full wet
    void setAmount(float amount) { reverb.SetAmount(amount); }

    // Decay time, 1.0 infinite
    void setTime(float time) { reverb.SetTime(time); }

    // High frequency damping, 0-1
    void setDamp(float damp) { reverb.SetLP(damp); }

    // Delay lines diffusion ratio, 0-1
    void SetDiffusion(float diffusion) { reverb.SetDiffusion(diffusion); }

    // Predelay length, 0-1
    void SetPredelayLength(float length) { reverb.SetPredelayLength(length); }

    void blockUpdate()
    {
        isBlockedUpdate = true;
        YIPHOP_COMPILER_BARRIER();
    }

    void unblockUpdate()
    {
        YIPHOP_COMPILER_BARRIER();
        isBlockedUpdate = false;
    }

  private:
    audio_block_t* inputQueueArray[2];
    Reverb reverb;
    uint16_t* buffer;
    uint16_t* buffer2;
    volatile bool isBlockedUpdate;
};
