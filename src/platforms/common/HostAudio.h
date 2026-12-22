#ifndef HOSTAUDIO_H_
#define HOSTAUDIO_H_

#include <inttypes.h>

// Sound output. The main loop renders the Tracker's audio blocks itself and
// queues them here, as many as there is room for, so the output device's
// clock paces the audio engine and no second thread ever runs it.
class HostAudio
{
  public:
    virtual ~HostAudio() {}

    // 16-bit stereo at sampleRate; latencyMs is how much audio to keep queued.
    virtual bool open(int sampleRate, int latencyMs) = 0;
    // Frames that can be queued now to keep the queue at the latency.
    virtual int room() = 0;
    // interleaved: frames left/right pairs, host order.
    virtual void write(const int16_t* interleaved, int frames) = 0;
    // Changes the latency while open (Config > System > Audio latency).
    virtual void setLatency(int latencyMs) = 0;
    // Sets the system output level to db (as apanel would) and returns
    // true, or returns false when the backend has none (HostCodec then
    // scales yiphop's own output instead).
    virtual bool setSystemGainDb(double db) { return false; }
    // Reads the system output level (the first channel's) into db.
    virtual bool getSystemGainDb(double& db) { return false; }
    // Whether setSystemGainDb can work (Config offers Volume affects).
    virtual bool hasSystemGain() const { return false; }

    // Audio input, opened only while the Tracker listens to it.
    virtual bool openInput() { return false; }
    virtual void closeInput() {}
    // Fills interleaved with exactly frames stereo frames and returns true,
    // or returns false when not enough input has arrived (the caller then
    // uses silence). Keeps about the output's latency buffered.
    virtual bool readInput(int16_t* interleaved, int frames) { return false; }
};

// The backends: HostBackends.h.

#endif
