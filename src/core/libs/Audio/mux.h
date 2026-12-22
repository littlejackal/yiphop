#ifndef audio_mux_h_
#define audio_mux_h_

#include <inttypes.h>
#include "AudioStream.h"

const uint8_t MUX_SIZE = 10;

class AudioMux : public AudioStream
{
  public:
    AudioMux(void) : AudioStream(MUX_SIZE, inputQueueArray), outChannel(0), muxEnabled(true)
    {
    }
    virtual void update(void);
    void setOut(uint8_t channel);
    void setEnabled(bool enabled);

  private:
    uint8_t outChannel;
    bool muxEnabled;
    audio_block_t* inputQueueArray[MUX_SIZE];
};

#endif
