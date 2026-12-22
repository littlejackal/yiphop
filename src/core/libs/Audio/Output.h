#ifndef OUTPUT_H_
#define OUTPUT_H_

#include "AudioStream.h"

class AudioOutputStream : public AudioStream
{
  public:
    AudioOutputStream()
      : AudioStream(kOutChannels, inputQueueArray)
    {
        begin();
    }

    virtual void update(void);
    void begin(void);
    void setOutBuffers(void* left, void* right);

  private:
    static const int kOutChannels = 2;

    audio_block_t* inputQueueArray[kOutChannels];
    void* outBuffers[kOutChannels];
};

#endif /* OUTPUT_H_ */
