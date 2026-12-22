#include <stddef.h>
#include <inttypes.h>
#include "Platform.h"
#include "Profiler.h"
#include "TrackerImpl.h"
#include "mtWavetableEnvelopes.h"
#include "core/interface.h"
#include "elapsedMillis.h"
#include "fileManager.h"
#include "mtAudioEngine.h"
#include "mtAudioExport.h"
#include "mtConfig.h"
#include "mtHardware.h"
#include "mtMidi.h"
#include "mtPadsBacklight.h"
#include "mtSequencer.h"
#include "mtSliceDetector.h"

#include <cr_section_macros.h>

//-----------------------------------  EXTERNAL RAM CONFIGURATION --------------------------------
// clang-format off
int16_t externalRamSampleMemory[SAMPLE_MEMORY_SIZE / 2];
int16_t externalRamDelayBuff[DELAY_MEMORY_SIZE / 2];
uint16_t externalRamReverbBuff[REVERB_MEMORY_SIZE / 2];
uint8_t externalRamScratchBuff[SHARED_SCRATCH_MEMORY_SIZE];

// clang-format on
int16_t* externalRamEffectsBuff = externalRamSampleMemory + (EDIT_BUFF_OFFSET / 2);
int16_t* externalRamSampleMemoryBegin = externalRamSampleMemory;

//--------------------------------------------------------------------------------------------------------------
static TrackerImpl instance;

extern void onSDCardSlotChange(bool state);

void startDisplay(Platform* platform)
{
    display.begin(platform->getDisplayDriver(), platform->getTimer());


    display.turnOn();
}

Tracker* Tracker::getInstance()
{
    return &instance;
}

TrackerImpl* TrackerImpl::getInstance()
{
    return &instance;
}

Platform* TrackerImpl::getPlatform()
{
    return platform;
}


const char* Tracker::getVersion()
{
    return "1.0";
}

void TrackerImpl::init(Platform* platform)
{
    this->platform = platform;

    initWavetableEnvelopes();

    Timer* timer = getPlatform()->getTimer();
    elapsedMicros::init(timer);
    elapsedMillis::init(timer);
    elapsedMicrosAudio::init(timer);
    elapsedMillisAudio::init(timer);

    midiInit(platform->getUartMidi());

    platform->getFileSystem()->setMountEventCallback(onSDCardSlotChange);

    engine.init(platform, NULL);
    sequencer.init();
    sequencer.setCrcCalculator(platform->getCrcCalculator());
    padsBacklight.init(500, platform->getLeds());
    exporter.init(platform->getFileSystem());
    Profiler::getInstance()->init();
    newFileManager.setCrcCalculator(platform->getCrcCalculator());

    initConfig(platform);
    // UI init at the end
    mtInterface.begin(platform, NULL);

    bool stereoSampleMode = true;

    newFileManager.init(platform->getFileSystem(), NULL, stereoSampleMode);

    interfaceGlobals.devMode = platform->getFileSystem()->exists("/.develop");

}

void TrackerImpl::update()
{
    engine.updateSdStream();
    display.update();
    engine.updateSdStream();
    padsBacklight.update();
    exporter.update();
    sliceDetector.update();
    newFileManager.update();
    mtInterface.update();
    engine.updateSdStream();
    sequencer.update();
}

void TrackerImpl::updateAudioBuffers(void* left, void* right, int length)
{
    if (AudioStream::renderMode)
    {
        return;
    }
    if (platform != NULL)
    {
        midiSetAudioBlockStartUs(platform->getTimer()->micros());
    }
    Profiler::getInstance()->startMeasuringAudio();
    midiUpdate();

    // Exact hardware I2S sample rate:
    // - IMX (Tracker+ and Tracker Mini): PLL4 = 24 MHz * (37 + 15168/24000) / 2 / 4 / 10 / 256 = 44100.0 Hz
    // - MK66 (Original Tracker): F_CPU = 180 MHz * 16 / 255 / 256 = 44117.6470588 Hz
    static const float kAudioSampleRate = 44117.6470588f;

    float updateIntervalSeconds = length / kAudioSampleRate;
    sequencer.tick(updateIntervalSeconds);

    engine.update();

    engine.updateAudioBuffers(left, right, length);
    Profiler::getInstance()->stopMeasuringAudio();
}

void TrackerImpl::updateInputAudioBuffers(void* dataI2s, int length)
{
    engine.updateInputAudioBuffers(dataI2s, length);
}

void (*TrackerImpl::getStartDisplayFunc())(Platform*)
{
    return startDisplay;
}
