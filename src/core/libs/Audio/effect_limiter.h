#ifndef LIBS_AUDIO_EFFECT_LIMITER_H_
#define LIBS_AUDIO_EFFECT_LIMITER_H_

#include <inttypes.h>
#include "AudioStream.h"

const uint8_t LIMITER_DELAY = 5;

class AudioEffectLimiter : public AudioStream
{
  public:
    AudioEffectLimiter(void) : AudioStream(2, inputQueueArray), relaxed(false), g(1.0)
    {
    }

    void begin();
    void setThreshold(uint16_t threshold);
    void setAttack(uint16_t attack);
    void setRelease(float release);
    void setSidechainEnable(bool isEnable);
    float getAverageGainChange();
    bool isAvailableGainToGet();
    virtual void update(void);

    void processSidechain();
    void processMainStream();
    void blockUpdate();
    void unblockUpdate();

  private:
#ifdef AUDIO_NULL_IS_SILENCE
    bool isSteadyOnSilence(bool sidechain) const;
    // the last block was silent input and left the whole state (gain, peak detector, delay lines) as it found it
    volatile bool relaxed;
#endif
    audio_block_t* inputQueueArray[2];
    int16_t inputStorageBuffer[LIMITER_DELAY];
    int16_t outputStorageBuffer[LIMITER_DELAY];
    uint16_t threshold;
    float g;
    uint16_t xpeak;
    float attackTime;
    float releaseTime;
    uint16_t a;
    float coeff;
    float f;
    float averageGain;
    float sumGain;
    bool isAverageGain;
    bool isSideChainEnable;
    bool isBlocked;
};

#endif /* LIBS_AUDIO_EFFECT_LIMITER_H_ */
