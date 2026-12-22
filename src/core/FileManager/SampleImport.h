#ifndef FILEMANAGER_SAMPLEIMPORT_H_
#define FILEMANAGER_SAMPLEIMPORT_H_

#include <stddef.h>
#include "FileManagerOperation.h"
#include "wavHeaderReader.h"

#include <inttypes.h>

class SampleImport : public FileManagerOperation
{
  public:
    SampleImport()
      : importLoadMode(SampleLoadMode::kRam),
        importSourcePath(NULL),
        importSourceList(NULL),
        oldSamplesSize(0)
    {
    }
  private:
  public:
    virtual void update();
    virtual float getProgress();

    bool importSamplesToProject(const char* sourceDirPath,
                                char* const* sourceFileList,
                                uint16_t fileFrom,
                                uint16_t fileTo,
                                uint8_t instrumentSlot,
                                uint16_t dataFrom,
                                uint16_t dataTo,
                                bool isLofi,
                                SampleChannelMode sampleMode,
                                SampleLoadMode loadMode = SampleLoadMode::kRam);
    bool importSampleToProject(char* filePath,
                               char* fileName,
                               uint8_t instrumentSlot,
                               SampleChannelMode sampleMode);

  private:
    enum SampleImportStep
    {
        initStep,
        moveMemory,
        loadSampleData,
        saveInstrumentStructToWorkspace,
        saveInstrumentSampleToWorkspace,
        finishStep
    };

    SampleImportStep operationStep;
    SampleLoadMode importLoadMode;

    uint32_t currentInstrumentFileStructSize;
    int currentInstrument;
    uint8_t sampleLoadState;

    const char* importSourcePath;
    char* const* importSourceList;

    uint16_t importCurrentFileIdx;
    uint16_t importExplorerSlotFrom;
    uint16_t importExplorerSlotTo;

    int8_t importStartSlot;
    int8_t importEndSlot;
    uint8_t firstSlotToMoveInMemory;

    uint16_t importDataFrom;
    uint16_t importDataTo;
    bool importIsLofi;
    SampleChannelMode sampleChannelMode;

    uint32_t oldSamplesSize;

    uint32_t memoryToImportTotal;
    uint32_t memoryToImportDone;

    void importSamplesToWorkspaceInit();
    void importSamplesToWorkspaceFinish();

    void loadImportingSamplesData(FileManagerOperation::SampleLoadData* sampleImportData,
                                  const char* sourceFilePath,
                                  char* const* sourceFileNameList);
    void fillImportStruct(int idx,
                          FileManagerOperation::SampleLoadData* sampleImportData,
                          strWavFileHeader* sampleHead,
                          uint32_t fileWaveDataSize,
                          SampleChannelMode channelMode,
                          uint16_t dataFrom,
                          uint16_t dataTo);

    bool loadSampleDataToMemeory(int idx, FileManagerOperation::SampleLoadData* sampleImportData);
    bool saveStreamedImportSampleToWorkspace(
      int idx, FileManagerOperation::SampleLoadData* sampleImportData);
};

#endif /* FILEMANAGER_SAMPLEIMPORT_H_ */
