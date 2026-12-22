#ifndef HOST_PLATFORM_H_
#define HOST_PLATFORM_H_

#include "yiphopLog.h"
#include "yiphopFolders.h"
#include <stdio.h>
#include <stdlib.h>
#include "ConfigManager.h"
#include "DisplayDriver.h"
#include "HostFileSystem.h"
#include "Platform.h"
#include "Ft812Renderer.h"
#include "HostAudio.h"
#include "HostMidi.h"
#include "mtStructs.h"
#include <math.h>

#include <stdio.h>
#include <string>

// Stand-ins for the Tracker hardware. M0 only needs them to exist and do
// nothing harmful; later milestones replace the display, input and audio ones.

class HostTimer : public Timer
{
  public:
    HostTimer();
    virtual uint32_t millis();
    virtual uint32_t micros();
    virtual void delay(int ms);
    virtual uint32_t clockCycles();
    virtual uint32_t clockCyclesPerUs();

    // Virtual time for offline renders: the clock moves only when advanceUs()
    // or delay() moves it, plus 1 us per read so that wait loops still end
    // (not while held: holdTime()).
    // Everything that reads the clock (random seeds included) then sees the
    // same values on every run.
    void setVirtual(bool enable);
    void advanceUs(uint64_t us);
    virtual void holdTime(bool hold);
    bool isVirtual() const { return virtualTime; }

    // This clock in 64 bits; reading it does not move virtual time.
    uint64_t nowUs() const;
    // To and from hostClockUs(). With virtual time, "from" is now.
    uint64_t fromHostClock(uint64_t us) const;
    uint64_t toHostClock(uint64_t us) const { return us + startUs; }

    // MIDI clock ticks go to midi, with their place in the audio block
    // being rendered. The Tracker reads micros() at the start of a block
    // (beginBlock() just before) and again just before it schedules a tick.
    void setMidi(HostUartMidi* midi);
    void beginBlock();
    virtual void scheduleMidiClockUs(uint32_t delayUs, void (*callback)());
    virtual void cancelMidiClock();

  private:
    uint64_t startUs;
    bool virtualTime;
    uint64_t virtualUs;
    int holdDepth;
    HostUartMidi* midi;
    bool blockStartWanted;
    uint32_t blockStartUs; // the first micros() of the block
    uint32_t lastMicros;   // the last one
};

// Buttons or pads, driven by the window's input mapping (HostInput). Like
// the Tracker's switch driver, a held switch reports kHold after the hold
// time and then again every kHoldRepeatMs (the interface turns holds of the
// arrow keys into repeated presses).
class HostSwitchGroup : public SwitchGroup
{
  public:
    static const int kMaxSwitches = 64;
    static const int kDefaultHoldMs = 500;
    static const int kHoldRepeatMs = 100;

    typedef void (*Action)(uint8_t);
    HostSwitchGroup(Action press, Action release, Action hold);

    virtual void setHoldTime(int timeMs);
    virtual bool isButtonPressed(int buttonIdx);
    virtual void setActionCallback(ActionType action, void (*callback)(uint8_t));

    void press(int idx, uint32_t nowMs);
    void release(int idx);
    void releaseAll();
    void update(uint32_t nowMs);
    bool anyDown() const;

  private:
    Action callbacks[3];
    int holdTimeMs;
    int downCount;
    bool down[kMaxSwitches];
    uint32_t nextHoldMs[kMaxSwitches];
};

// The pad LEDs, kept for the desktop key panel.
class HostLeds : public Leds
{
  public:
    static const int kCount = 48;
    HostLeds();
    virtual void setLed(int idx, bool enabled, int brightness);
    // 0 when off, else the brightness the firmware asked for (at least 1).
    int level(int idx) const { return idx >= 0 && idx < kCount ? levels[idx] : 0; }
    // Counts changes, so the window knows when to redraw.
    uint32_t changes() const { return changeCount; }

  private:
    int levels[kCount];
    uint32_t changeCount;
};

class HostEncoder : public Encoder
{
  public:
    virtual void setAcceleration(int acceleration);
    virtual void setResolution(int resolution);
};

class HostCodec : public Sgtl5000
{
  public:
    HostCodec() : inputActive(false), volume(-1.0f), output(0), target(255), softGain(65536), systemDb(1000.0), fixedQuiet(false) {}
    virtual void setInputActive(bool active)
    {
        if (active != inputActive && getenv("YIPHOP_AUDIO_DEBUG") != 0)
            yiphopLog("yiphop: audio input %s\n", active ? "wanted" : "released");
        inputActive = active;
    }
    bool isInputActive() const { return inputActive; }

    virtual void init() {}
    virtual void setInputType(InputType) {}
    virtual void setHeadphoneSource(HeadphoneSource) {}
    virtual void setLineInLevel(int) {}
    virtual void setMicGain(int) {}
    virtual void setHeadphoneMuted(bool) {}
    // value 0..1 (config volume / 100): the Tracker's headphone level,
    // -51.5 to +12 dB with 81 shown as 0 dB, given to the host output.
    // Config > System > Volume affects (mtConfig.general.volumeTarget)
    // picks where it goes: the system output level, or a gain on yiphop's
    // own output (also where the backend has no system level). Neither
    // touches what is rendered or exported.
    virtual void setMasterVolume(float value)
    {
        volume = value;
        apply();
    }
    // The output the volume goes to (0 when there is none); takes the
    // volume set so far.
    void attachOutput(HostAudio* audio)
    {
        output = audio;
        apply();
    }
    void setVolumeTarget(uint8_t value)
    {
        if (value == target)
            return;
        target = value;
        apply();
    }
    uint8_t volumeTarget() const { return target; }
    // The undocumented --prjdbgfixvol: yiphop's own output stays very quiet
    // (-40 dB, not off) whatever the volume says, and the system level is
    // left alone; the engine does all its work as usual.
    void setFixedQuiet(bool on)
    {
        fixedQuiet = on;
        apply();
    }
    // With Volume affects = System: when the system level is no longer what
    // yiphop set (apanel moved it), returns true with the master volume
    // (0..100) that shows it. Main loop, a few times a second.
    bool systemVolumeChanged(uint8_t& volumeOut)
    {
        double db;
        if (output == 0 || fixedQuiet || target != kVolumeTargetSystem || volume <= 0.0f ||
            !output->getSystemGainDb(db))
            return false;
        if (db > systemDb - 0.05 && db < systemDb + 0.05)
            return false;
        systemDb = db;
        double v = (db - MIN_ANALOG_VOLUME_IN_DB) * 100.0 /
                   (MAX_ANALOG_VOLUME_IN_DB - MIN_ANALOG_VOLUME_IN_DB);
        int value = v < 0.0 ? 0 : (v > 100.0 ? 100 : (int)(v + 0.5));
        // Not 0: that is the Tracker's mute here. The lowest level is 1.
        if (value < 1)
            value = 1;
        volume = value / 100.0f;
        volumeOut = (uint8_t)value;
        return true;
    }
    // The gain on yiphop's own output, 65536 = unity (read by the audio pass).
    int32_t outputGain() const { return softGain; }
    static double gainDb(float value)
    {
        if ((int)(value * 100.0f + 0.5f) == MASTER_VOLUME_DEFAULT)
            return 0.0;
        return MIN_ANALOG_VOLUME_IN_DB + value * (MAX_ANALOG_VOLUME_IN_DB - MIN_ANALOG_VOLUME_IN_DB);
    }
    virtual void setAutoVolumeEnabled(bool) {}
    virtual void configureAutoVolume(AutoVolumeParams*) {}
    virtual void setEnhanceBassEnabled(bool) {}
    virtual void configureEnhanceBass(EnhanceBassParams*) {}
    virtual void setEqualizerType(EqualizerType) {}
    virtual void configureFiveBandEqualizer(float*) {}
    virtual void enableSurroundSound(bool) {}
    virtual void configureSurroundSound(SurroundSoundParams*) {}
    virtual void enableHardwareProcessor(bool) {}

  private:
    // Volume 0 is the Tracker muting its output (file loads, exports, the
    // recorder): silence yiphop's own output and leave the system level.
    // Until the config is read (target 255) only yiphop's own output.
    void apply()
    {
        if (output == 0 || volume < 0.0f)
            return;
        if (volume <= 0.0f)
        {
            softGain = 0;
            return;
        }
        if (fixedQuiet)
        {
            softGain = 655; // -40 dB
            return;
        }
        double db = gainDb(volume);
        if (target == kVolumeTargetSystem && output->setSystemGainDb(db))
        {
            softGain = 65536;
            output->getSystemGainDb(systemDb); // as the device took it
        }
        else
            softGain = (int32_t)(65536.0 * pow(10.0, db / 20.0) + 0.5);
    }
    bool inputActive;
    float volume; // last setMasterVolume value, -1 before the first
    HostAudio* output;
    uint8_t target;
    volatile int32_t softGain;
    double systemDb; // the system level as yiphop last set or saw it
    bool fixedQuiet;
};

class HostCrcCalculator : public CrcCalculator
{
  public:
    virtual uint32_t calculate32bitCrc(const uint8_t* data, const uint16_t datalen);
};

// The Tracker keeps settings in EEPROM. Here they live in a text file
// (HostConfigText), read into an in-memory image of the EEPROM at start and
// written back on every change.
class HostConfigManager : public ConfigManager
{
  public:
    static const int kSize = 4096;

    HostConfigManager();
    virtual bool readData(int address, void* data, int size);
    virtual void writeData(int address, void* data, int size);

    // The folders (YiphopFolder) as the settings file has them: "~" or
    // "~/..." for the home folder, an absolute path, or "": the data
    // folder's own for Projects and Samples, inside the Projects folder for
    // Export and Mod. With homeFolders they default to ~/Documents/Y/
    // Projects, Samples, Exports and MOD; otherwise all to "".
    void init(const std::string& path, bool homeFolders);
    const std::string& folder(int which) const { return folders[which]; }
    // The MIDI backend and its ports (midiHost.backend; midiHost.net for the
    // backend "net", midiHost.port for the others; --midi and --midi-port
    // override them). Default "none" and "". Setting one writes the file.
    const std::string& midiBackend() const { return midiBackendSetting; }
    const std::string& midiPort(const std::string& backend) const
    {
        return backend == "net" ? midiNetSetting : midiPortSetting;
    }
    void setMidiBackend(const std::string& backend);
    void setMidiPort(const std::string& backend, const std::string& port);
    const std::string& path() const { return textPath; }

  private:
    std::string textPath;
    std::string folders[kYiphopFolderCount];
    bool homeFolders;
    std::string midiBackendSetting;
    std::string midiPortSetting;
    std::string midiNetSetting;
    void setDefaultFolders();
    uint8_t memory[kSize];
    void writeText();
};

// Keeps RAM_G and the chip's two display-list buffers (one shown, one being
// written; a swap exchanges them) and renders the shown one on request.
class HostDisplayDriver : public DisplayDriver
{
  public:
    static const uint32_t kRamGSize = 1024 * 1024;

    HostDisplayDriver();
    virtual ~HostDisplayDriver();

    virtual void setPowerState(bool) {}
    virtual void setBrightness(int) {}
    virtual void setRotation(int) {}
    virtual void getImgProps(uint32_t& addr, uint32_t& width, uint32_t& height);
    virtual uint32_t getDisplayListOffset() { return 0; }
    virtual void IncCMDOffset(uint16_t) {}
    virtual void WriteData32(uint32_t) {}
    virtual void beginCoProList() {}
    virtual void beginCoProListNoCheck() {}
    virtual void endCoProList() {}
    virtual void awaitCoProEmpty() {}
    virtual uint8_t isCoProEmpty() { return 1; }
    virtual void writeDataRAMG(const uint8_t* imgData, uint32_t dataSize, uint32_t destAddress);
    virtual void writeFontRAMG(const uint8_t* imgData, uint32_t dataSize, uint32_t destAddress);
    virtual void readDataRAMG(uint8_t* imgData, uint32_t dataSize, uint32_t sourceAddress);
    virtual void readBackDataRAMG(uint8_t* imgData, uint32_t dataSize, uint32_t sourceAddress);
    virtual uint8_t sendString(const char*, uint32_t) { return 0; }
    virtual void writeDataToCMD(const uint8_t*, uint32_t) {}
    virtual void writeDisplayList(uint32_t offset, const uint32_t* words, uint32_t count);
    virtual void swapDisplayList();
    virtual bool isDisplayListSwapPending() { return false; }
    virtual Screen* getScreen();
    virtual void presentScreen(const ScreenRect* boxes, uint8_t count);

    // Draw the controls through display lists, as the chip is fed, instead
    // of straight into the frame (--draw lists; also while recording).
    void setDrawLists(bool lists) { drawLists = lists; }
    // The boxes of the screen changed since the last call, at most max
    // (more become one). Returns how many.
    int takeChanged(ScreenRect* out, int max);

    uint32_t getFrameCount() const { return frameCount; }

    // Renders the list on screen and returns its pixels (0xAARRGGBB).
    const uint32_t* renderFrame();
    Ft812Renderer& getRenderer() { return *renderer; }

    // Records every shown list, and RAM_G at finishRecording(), for
    // src/tools/replay_frames.cpp.
    bool startRecording(const char* path);
    void finishRecording();

  private:
    uint8_t* ramG;
    uint32_t frameCount;
    uint32_t lists[2][Ft812Renderer::kDisplayListWords];
    int shownList;
    Ft812Renderer* renderer;
    FILE* recording;
    bool drawLists;
    bool screenUsed;
    static const int kMaxChanged = 16;
    ScreenRect changed[kMaxChanged];
    int changedCount;
};

class HostPlatform : public Platform
{
  public:
    HostPlatform();

    // configPath: the settings file; 0 for .config.set in the data folder.
    // homeFolders: Projects and Samples default to folders in the home
    // folder (the default data folder); otherwise, with --data-dir, to the
    // data folder's own. The settings file can name others either way.
    bool init(const char* dataDir, const char* configPath = 0, bool homeFolders = false);
    // Mounts the folders the settings name (Export and Mod inside the
    // Projects folder unless set); a folder that is missing and cannot be
    // created falls back to the data folder's.
    void applyFolders();
    // For yiphopFolders.h.
    const char* folderText(YiphopFolder which);
    void update();

    virtual void resetMCU();

    virtual Sgtl5000* getCodecAudio() { return &codec; }
    HostCodec& getHostCodec() { return codec; }
    virtual SwitchGroup* getButtons() { return &buttons; }
    virtual SwitchGroup* getPads() { return &pads; }
    virtual Leds* getLeds() { return &leds; }
    virtual Timer* getTimer() { return &timer; }
    virtual Encoder* getEncoder() { return &encoder; }
    virtual DisplayDriver* getDisplayDriver() { return &displayDriver; }
    virtual UartMidi* getUartMidi() { return &uartMidi; }
    HostUartMidi& getHostMidi() { return uartMidi; }
    virtual ConfigManager* getConfigManager() { return &configManager; }
    virtual FileSystem* getFileSystem() { return &fileSystem; }
    virtual CrcCalculator* getCrcCalculator() { return &crcCalculator; }
    virtual SystemInfo* getSystemInfo() { return &systemInfo; }

    HostDisplayDriver& getHostDisplay() { return displayDriver; }
    HostSwitchGroup& getHostButtons() { return buttons; }
    HostSwitchGroup& getHostPads() { return pads; }
    HostLeds& getHostLeds() { return leds; }
    HostTimer& getHostTimer() { return timer; }
    HostConfigManager& getHostConfigManager() { return configManager; }

  private:
    HostCodec codec;
    HostSwitchGroup buttons;
    HostSwitchGroup pads;
    HostLeds leds;
    HostTimer timer;
    HostEncoder encoder;
    HostDisplayDriver displayDriver;
    HostUartMidi uartMidi;
    HostConfigManager configManager;
    HostFileSystem fileSystem;
    HostCrcCalculator crcCalculator;
    SystemInfo systemInfo;
    std::string folderTexts[kYiphopFolderCount]; // folderText
    std::string settingsFileText;
};

#endif
