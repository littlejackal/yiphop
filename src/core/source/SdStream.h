#ifndef SOURCE_SDSTREAM_H_
#define SOURCE_SDSTREAM_H_

#include <stddef.h>
#include <inttypes.h>
#include "Platform.h"

struct strWavFileHeader;

class SdStream
{
  public:
    SdStream() : isActive(false), isFileOpened(false), readIdx(0), wavfile(NULL) {}
  private:
  public:
    // bufferSize should be power of 2
    void init(FileSystem* fileSystem, void* buffer, int bufferSize);
    bool startStream(const char* filepath,
                     strWavFileHeader* header,
                     uint16_t from,
                     uint16_t to,
                     uint32_t* currentPosition,
                     uint32_t* endPosition,
                     uint8_t* fileType);
    void endCurrentStream();
    void update();
    int readFromStream(int bytes, void* buffer);
    bool isStreamActive();

  private:
    static const int kWriteBuffers = 3;
    static const int kReadBuffers = 1;
    static const int kHelpingBuffers = 1;
    static const int kNextReadBufferIdx = 0;

    bool isAnyEmptyBuffer();
    int getFirstEmptyBufferIdx();
    void switchBuffer();
    void fillBuffer(bool align = false);
    bool isBufferRead();
    bool handleFileDecapsulation(const char* path,
                                 strWavFileHeader* header,
                                 uint16_t from,
                                 uint16_t to,
                                 uint32_t* currentPosition,
                                 uint32_t* endPosition,
                                 uint8_t* fileType);
    void fillWavHeaderForInstrumentFile(strWavFileHeader* header, size_t length, int channels);
    void makeBufferInterleaved(uint8_t*& buffer, int channelDataLength);

    FileSystem* fileSystem;
    bool isActive;
    bool isFileOpened;
    int readIdx;
    FileSystem::FileHandle wavfile;

    struct Buffer
    {
        uint8_t* address;
        int storedDataSize;
        bool isFilled;
    };

    Buffer readBuffer;
    Buffer writeBuffers[kWriteBuffers];
    Buffer helpingBuffer;

    int bufferSize;
    bool isSourceInterleaved;
    int dataLength;
};

#endif /* SOURCE_SDSTREAM_H_ */
