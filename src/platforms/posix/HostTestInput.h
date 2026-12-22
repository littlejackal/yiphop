#ifndef HOSTTESTINPUT_H_
#define HOSTTESTINPUT_H_

#include <inttypes.h>
#include <stddef.h>
#include <vector>

// Simulated sound input for tests (--audio-in FILE): stands in for the sound
// backend's input, on any backend and without one. Each time the Tracker
// opens its input it hears a second of silence, then the file over and over.
class HostTestInput
{
  public:
    HostTestInput() : channels(1), position(0), silence(0) {}

    // A 16-bit PCM WAV at 44.1 kHz, mono or stereo; logs why and returns
    // false if it is not one.
    bool load(const char* path);
    bool loaded() const { return !samples.empty(); }

    void start();
    // Fills interleaved with frames left/right pairs.
    void read(int16_t* interleaved, int frames);

  private:
    std::vector<int16_t> samples; // interleaved when stereo
    unsigned channels;
    size_t position; // in samples
    int silence;     // frames still to come before the file
};

#endif
