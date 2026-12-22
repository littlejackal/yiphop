#ifndef EXPORTER_MTAUDIOEXPORT_H_
#define EXPORTER_MTAUDIOEXPORT_H_

#include <stddef.h>
#include <inttypes.h>
#include "AudioStream.h"
#include "Platform.h"
#include "elapsedMillis.h"
#include "wavHeaderReader.h"

enum enExportType
{
    exportSong = 0,
    exportSongStems,
    exportPattern,
    exportPatternStems,

    exportPatternSelection,

    exportTypesCount
};

const uint8_t numOfAudioBlocksInPacket = 70; // ile blokow w buforze na 1 stem

class mtAudioExport
{
  public:
    mtAudioExport()
      : fileSystem(NULL),
        totalExportTimer(0),
        stemSelectionMask(0x07FF),
        bufferedBlocks(),
        maxStemInCurrentExport(0),
        seqTimerPeriod(0),
        seqTimerLastExecutionTime(0),
        seqTimerRemainder(0.0),
        lastSequenceStep(false),
        selectedMode(exportPattern),
        songLength(1),
        maxBlocksForStem(numOfAudioBlocksInPacket),
        multipacketsInRawTotal(0),
        lastMultipacketBlocksCount(0),
        consecutiveEmptyBuffers(0),
        renderFinished(false)
    {
    }
  private:

  public:
    enum exportStatus
    {
        statusIdle,
        statusRender,

        statusRawToWavs_init,
        statusRawToWavs_startWav,
        statusRawToWavs_update,
        statusRawToWavs_finish
    };

    void init(FileSystem* fileSystem);
    void update();

    void start(const char* path, uint8_t mode);
    void cancel();

    uint8_t getStatus();
    uint8_t getProgress();
    void setOnLastStep();
    uint32_t getRenderLength();

    enum enStem
    {
        stem_tracks_start,
        stem_track_1 = stem_tracks_start,
        stem_track_2,
        stem_track_3,
        stem_track_4,
        stem_track_5,
        stem_track_6,
        stem_track_7,
        stem_track_8,


        stem_reverb,
        stem_delay,

        stem_master,

        stem_totalCount
    };

  private:
    FileSystem* fileSystem;

    elapsedMillis totalExportTimer;

    uint16_t stemSelectionMask;

    uint32_t bytesWrittenInStem[stem_totalCount];
    uint16_t bufferedBlocks[stem_totalCount];

    uint8_t maxStemInCurrentExport;

    uint32_t seqTimerPeriod;
    uint32_t seqTimerLastExecutionTime;
    float seqTimerRemainder;

    bool lastSequenceStep;
    enExportType selectedMode;

    uint16_t songLength;

    uint16_t maxBlocksForStem;

    uint32_t multipacketsInRawTotal; // ile multipaczek zrzucone do SD
    uint32_t lastMultipacketBlocksCount;

    int consecutiveEmptyBuffers;
    int fxTimeBuffers;
    int buffersAfterStop;

    bool renderFinished;

    static const float kAudioSampleRate;

    static const int kMaxExportTimeAfterStopSequenceSec = 60;
    static const int kMaxBuffersAfterStop =
      (kMaxExportTimeAfterStopSequenceSec * 44100) / AUDIO_BLOCK_SAMPLES;

    void updateRender();
    void rawToWavs_init();
    void rawToWavs_startWav();
    void rawToWavs_update();
    void rawToWavs_finish();
    void handleStem(uint8_t stemIdx);
    void handleError(uint16_t);

    bool isStemActive(int stemIdx);
    bool exportOnlyMaster();

    void saveMasterBufferToSD(uint8_t);
    void saveRawStemsBufferToSD(uint8_t closeFile);

    bool isBufferSilent(const int16_t* buffer);

    void setExternalSettings();
    void callBackExternalSettings();

    void finishRender();
    void runSequence();

    float getRawToWavProgress();

    struct strRawToWav
    {
        strRawToWav() : stemIndex(0), currentMultipacket(0), totalPacketProcessed(0) {}

        uint8_t stemIndex;

        uint32_t currentMultipacket;
        uint32_t totalPacketProcessed;

    } raw;

    exportStatus status;
};

extern mtAudioExport exporter;

#endif /* EXPORTER_MTAUDIOEXPORT_H_ */
