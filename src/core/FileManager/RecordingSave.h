#ifndef FILEMANAGER_RECORDINGIMPORT_H_
#define FILEMANAGER_RECORDINGIMPORT_H_

#include <stddef.h>
#include "FileManagerOperation.h"
#include <vector>

#include "Platform.h"

#include "Optional.h"
#include <inttypes.h>

class RecordingSave : public FileManagerOperation
{
  public:
    virtual void update();

    bool saveRecordedSound(char* filePath,
                           char* fileName,
                           Optional<int8_t> instrIdx,
                           const int16_t* leftChannelAddress,
                           const int16_t* rightChannelAddress,
                           uint32_t length);
    virtual float getProgress();

  private:
    enum RecordingImportStep
    {
        saveRecordedFile,
        saveInstrumentStruct,
        copySampleData,
        finishStep
    };

    struct SdCardFileSaveContext
    {
        SdCardFileSaveContext() : file(NULL) {}

        FileSystem::FileHandle file;
        std::vector<const int16_t*> soundAddress;
        uint32_t soundLength;
        bool isActive;
        uint32_t savedSoundData;
    };

    struct InstrumentSaveContext
    {
        int importInstrumentIdx;
        uint8_t* memoryAddressR;
        uint8_t* memoryAddressL;
        uint32_t channelDataSizeBytes;
    };

    bool saveRecording();
    bool updateSave();
    void finishSave();
    void prepareInstrumentStruct(int idx, char* name);
    bool saveStereoDataToWorkspace(int idx,
                                   uint8_t* dataSourceAddressL,
                                   uint8_t* dataSourceAddressR,
                                   uint32_t dataSizeBytes);
    void saveRecordingFinish();
    SdCardFileSaveContext sdCardFileSaveContext;
    InstrumentSaveContext instrumentSaveContext;

    RecordingImportStep operationStep;
};

#endif /* FILEMANAGER_RECORDINGIMPORT_H_ */
