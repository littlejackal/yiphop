#ifndef AUDIOENGINE_VOICESTREAMMANAGER_H_
#define AUDIOENGINE_VOICESTREAMMANAGER_H_

#include <stddef.h>
#include "Platform.h"
#include "config.h"
#include "mtStructs.h"
#include <inttypes.h>

class VoiceStreamManager
{
  public:
    VoiceStreamManager() : fs(NULL), isSuspended(false) {}
  private:
  public:
    static const int kVoiceCount = 8;
    static const int kMaxInstruments = 48;
    static const int kMaxChannels = 1;
    static const uint32_t kRingFrames = 16384; // 32 KB per channel (~371 ms ring buffer)
    static const uint32_t kChunkFrames = 4096; // 8 KB (16 sectors) per async ADMA2 read
    static const uint32_t kRingMask = kRingFrames - 1;
    static const uint32_t kLoopWrapFrames = 2048; // 4 KB per channel loop wrap pre-cache
    static const uint32_t kLookbehindFrames = 512;

    void init(FileSystem* fileSystem = NULL);

    // Non-blocking background scheduler (call from main loop / updateSdStream)
    void update();

    // Synchronous pump for offline rendering (call from mtAudioExport::updateRender)
    void updateSynchronous();

    // For while something else, like a USB host, owns the card: update() reads
    // nothing from it. Voices keep playing what they have in RAM, then silence.
    void setSuspended(bool suspended);

    // Voice lifecycle notifications (safe to call from Audio ISR)
    void notifyNoteOn(int voiceIdx,
                      int instrIdx,
                      uint32_t startFrame,
                      uint32_t loopStartFrame,
                      uint32_t loopEndFrame,
                      uint32_t endFrame,
                      uint8_t playMode,
                      bool isReverse,
                      float pitchSpeed,
                      uint32_t sliceCachedFrames = 0);
    void notifyNoteOff(int voiceIdx);
    void invalidateInstrumentVoices(int instrIdx);

    AUDIO_CORE_RAM bool getSlicePreCache(int instrIdx,
                                         uint8_t sliceIdx,
                                         int channel,
                                         uint32_t actualStartFrame,
                                         const int16_t*& outAddr,
                                         uint32_t& outFrames) const;

    AUDIO_CORE_RAM void updateVoicePlayhead(int voiceIdx,
                                            uint32_t absFrame,
                                            int8_t direction,
                                            float pitchSpeed);

    AUDIO_CORE_RAM int16_t getSample(int voiceIdx,
                                     int channel,
                                     uint32_t absFrame,
                                     const int16_t* preCacheBase,
                                     uint32_t preCacheFrames);

    // Per-instrument EXTERNAL_RAM metadata accessors
    char* getInstrumentStreamPath(int instrIdx);
    const char* getInstrumentStreamPath(int instrIdx) const;
    uint32_t* getInstrumentClmt(int instrIdx);
    const uint32_t* getInstrumentClmt(int instrIdx) const;
    WaveformPeakPoint* getInstrumentWaveformPeaks(int instrIdx, int channel);
    const WaveformPeakPoint* getInstrumentWaveformPeaks(int instrIdx, int channel) const;

    void clearInstrumentMetadata(int instrIdx);
    void copyInstrumentMetadata(int srcInstrIdx, int dstInstrIdx);
    void buildWaveformPeaksFromRam(int instrIdx,
                                   int channel,
                                   const int16_t* samples,
                                   uint32_t totalFrames);
    bool setupInstrumentStream(int instrIdx,
                               const char* filePath,
                               uint32_t dataOffset,
                               uint32_t totalFrames,
                               bool isStereo);
    bool rebindInstrumentStreamFile(int instrIdx,
                                    const char* filePath,
                                    uint32_t dataOffset);
    // For after the card was remounted: the files may have moved on it.
    void rebindAllInstrumentStreamFiles();
    void refreshInstrumentSliceCache(int instrIdx);
    void refreshInstrumentSingleSliceCache(int instrIdx, uint8_t sliceIdx);

    // Blocking read of arbitrary frame range from a streamed instrument's backing file
    // (used for zoomed waveform view, Sample Editor staging, ProjectSave, and Sample Export)
    bool readInstrumentFramesBlocking(int instrIdx,
                                      int channel,
                                      uint32_t startFrame,
                                      uint32_t frameCount,
                                      int16_t* dest);

    // Translate file byte offset to physical SD card LBA sector using instrument's CLMT
    bool translateOffsetToLba(int instrIdx,
                              uint32_t fileByteOffset,
                              uint32_t& outLbaSector,
                              uint32_t& outMaxContigSectors) const;

  private:
    struct VoiceStreamState
    {
        VoiceStreamState()
          : active(false),
            instrIdx(0),
            playMode(0),
            direction(1),
            isStereo(false),
            startFrame(0),
            endFrame(0),
            loopStartFrame(0),
            loopEndFrame(0),
            preCacheFrames(0),
            totalFrames(0),
            currentFrame(0),
            pitchSpeed(1.0f),
            validStartFrame(0),
            validEndFrame(0),
            ringSampleHash(0),
            loopWrapReady(false),
            loopWrapStartFrame(0),
            loopWrapEndFrame(0),
            generation(0),
            fadeInCounter(32)
        {
        }

        volatile bool active;
        volatile uint8_t instrIdx;
        volatile uint8_t playMode;
        volatile int8_t direction;
        volatile bool isStereo;
        volatile uint32_t startFrame;
        volatile uint32_t endFrame;
        volatile uint32_t loopStartFrame;
        volatile uint32_t loopEndFrame;
        volatile uint32_t preCacheFrames;
        volatile uint32_t totalFrames;
        volatile uint32_t currentFrame;
        volatile float pitchSpeed;

        volatile uint32_t validStartFrame;
        volatile uint32_t validEndFrame;
        volatile uint32_t ringSampleHash;

        volatile bool loopWrapReady;
        volatile uint32_t loopWrapStartFrame;
        volatile uint32_t loopWrapEndFrame;

        volatile uint32_t generation;
        volatile uint16_t fadeInCounter;
    };

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct AsyncTargetType
    {
        enum type
        {
            kNone = 0,
            kRingForward,
            kRingBackward,
            kLoopWrap
        };

        AsyncTargetType() : value_(0) {}
        AsyncTargetType(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    struct AsyncJob
    {
        AsyncJob()
          : inProgress(false),
            transferLaunched(false),
            voiceIdx(-1),
            instrIdx(0),
            channel(0),
            totalChannels(1),
            targetType(AsyncTargetType::kNone),
            fetchStartFrame(0),
            fetchFrameCount(0),
            intraSectorByteOffset(0),
            expectedGeneration(0)
        {
        }

        bool inProgress;
        bool transferLaunched;
        int voiceIdx;
        uint8_t instrIdx;
        uint8_t channel;
        uint8_t totalChannels;
        AsyncTargetType targetType;
        uint32_t fetchStartFrame;
        uint32_t fetchFrameCount;
        uint32_t intraSectorByteOffset;
        uint32_t expectedGeneration;
    };

    FileSystem* fs;
    VoiceStreamState voices[kVoiceCount];
    AsyncJob currentJob;
    bool isSuspended;

    bool rebuildInstrumentClmt(int instrIdx);
    bool startAsyncSectorReadForJob(uint8_t channel);
    void completeChannelTransfer();
    bool scheduleNextVoiceJob(bool synchronous);
    void fillJobSynchronously(const AsyncJob& job);
};

extern VoiceStreamManager voiceStreamManager;

#endif /* AUDIOENGINE_VOICESTREAMMANAGER_H_ */
