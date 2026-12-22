#ifndef FILEMANAGER_FILEMANAGEROPERATION_H_
#define FILEMANAGER_FILEMANAGEROPERATION_H_

#include <inttypes.h>

class cFileManager;

class FileSystem;

class FileManagerOperation
{
  public:
    virtual ~FileManagerOperation() {}

    static void init(FileSystem* fileSystem);
    virtual void update() = 0;
    virtual float getProgress() { return 1.0f; };

    enum SampleChannelMode
    {
        kLeft,
        kRight,
        kLeftAndRight
    };

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct SampleLoadMode
    {
        enum type
        {
            kRam = 0,
            kAuto = 1,
            kStream = 2
        };

        SampleLoadMode() : value_(0) {}
        SampleLoadMode(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    struct SampleLoadData
    {
        const char* filePath;
        const char* fileName;
        bool ptiFile;
        uint32_t fileOffset;

        uint16_t sourceFormat;
        uint16_t sourceChannelCount;
        uint16_t sourceBitsPerSample;
        uint32_t sourceSampleRate;

        uint32_t
          sourceAllChannelBytesPerSample; // bytes per one sample (of sample) [multiply channels]
        uint32_t sourceBytesPerSec;
        uint32_t sourceTotalSamplesCountPerChannel;

        bool highQualitySource;
        bool conversion;

        uint16_t destChannelCount;
        uint32_t destSampleCountPerChannel;
        bool shouldStream;
    };

  protected:
    friend class cFileManager;

    static FileSystem* fileSystem;

    void stopOperationWithError(uint8_t errorId);
};

#endif /* FILEMANAGER_FILEMANAGEROPERATION_H_ */
