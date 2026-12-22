#include "yiphopLog.h"
#include "HostPlatform.h"
#include "HostPanel.h"
#include "HostClock.h"
#include "HostConfigText.h"
#include "SdPaths.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

// Written by tools/buildinfo.sh at every link: "branch@commit", "+" when modified.
extern "C" const char yiphopGitInfo[];

namespace
{

uint64_t nowUs()
{
    return hostClockUs();
}

} // namespace

// ---------------------------------------------------------------- Timer

HostTimer::HostTimer()
    : startUs(::nowUs()), virtualTime(false), virtualUs(0), holdDepth(0), midi(0),
      blockStartWanted(false), blockStartUs(0), lastMicros(0)
{
}

uint64_t HostTimer::nowUs() const
{
    return virtualTime ? virtualUs : ::nowUs() - startUs;
}

uint64_t HostTimer::fromHostClock(uint64_t us) const
{
    if (virtualTime)
        return virtualUs;
    return us > startUs ? us - startUs : 0;
}

void HostTimer::setMidi(HostUartMidi* m)
{
    midi = m;
}

void HostTimer::beginBlock()
{
    blockStartWanted = true;
}

void HostTimer::scheduleMidiClockUs(uint32_t delayUs, void (*callback)())
{
    if (midi != 0)
        midi->clockTick(delayUs + (lastMicros - blockStartUs), callback);
    else if (callback != 0)
        callback();
}

void HostTimer::cancelMidiClock()
{
    if (midi != 0)
        midi->cancelClock();
}

void HostTimer::holdTime(bool hold)
{
    holdDepth += hold ? 1 : (holdDepth > 0 ? -1 : 0);
}

void HostTimer::setVirtual(bool enable)
{
    virtualTime = enable;
    virtualUs = 0;
}

void HostTimer::advanceUs(uint64_t us)
{
    virtualUs += us;
}

uint32_t HostTimer::millis()
{
    if (virtualTime)
        return (uint32_t)((holdDepth > 0 ? virtualUs : ++virtualUs) / 1000u);
    return (uint32_t)(nowUs() / 1000u);
}

uint32_t HostTimer::micros()
{
    if (virtualTime && holdDepth == 0)
        ++virtualUs;
    uint32_t us = (uint32_t)nowUs();
    lastMicros = us;
    if (blockStartWanted)
    {
        blockStartWanted = false;
        blockStartUs = us;
    }
    return us;
}

void HostTimer::delay(int ms)
{
    if (ms <= 0)
        return;
    if (virtualTime)
        virtualUs += (uint64_t)ms * 1000u;
    else
        usleep((useconds_t)ms * 1000u);
}

// The profiling code divides cycle counts by cycles per microsecond; a 1 MHz
// "clock" keeps those numbers in microseconds.
uint32_t HostTimer::clockCycles()
{
    return micros();
}

uint32_t HostTimer::clockCyclesPerUs()
{
    return 1;
}

// ---------------------------------------------------------------- Buttons, pads, LEDs, encoder

HostSwitchGroup::HostSwitchGroup(Action press, Action release, Action hold)
    : holdTimeMs(kDefaultHoldMs),
      downCount(0)
{
    callbacks[kPress] = press;
    callbacks[kRelease] = release;
    callbacks[kHold] = hold;
    memset(down, 0, sizeof(down));
    memset(nextHoldMs, 0, sizeof(nextHoldMs));
}

void HostSwitchGroup::setHoldTime(int timeMs)
{
    holdTimeMs = timeMs > 0 ? timeMs : kDefaultHoldMs;
}

bool HostSwitchGroup::isButtonPressed(int idx)
{
    return idx >= 0 && idx < kMaxSwitches && down[idx];
}

void HostSwitchGroup::press(int idx, uint32_t nowMs)
{
    if (idx < 0 || idx >= kMaxSwitches || down[idx])
        return;
    down[idx] = true;
    downCount++;
    nextHoldMs[idx] = nowMs + holdTimeMs;
    if (callbacks[kPress])
        callbacks[kPress]((uint8_t)idx);
}

void HostSwitchGroup::release(int idx)
{
    if (idx < 0 || idx >= kMaxSwitches || !down[idx])
        return;
    down[idx] = false;
    downCount--;
    if (callbacks[kRelease])
        callbacks[kRelease]((uint8_t)idx);
}

void HostSwitchGroup::releaseAll()
{
    for (int i = 0; i < kMaxSwitches; i++)
        release(i);
}

bool HostSwitchGroup::anyDown() const
{
    return downCount > 0;
}

void HostSwitchGroup::update(uint32_t nowMs)
{
    for (int i = 0; i < kMaxSwitches; i++)
    {
        if (down[i] && (int32_t)(nowMs - nextHoldMs[i]) >= 0)
        {
            nextHoldMs[i] = nowMs + kHoldRepeatMs;
            if (callbacks[kHold])
                callbacks[kHold]((uint8_t)i);
        }
    }
}

void HostSwitchGroup::setActionCallback(ActionType action, void (*callback)(uint8_t))
{
    if (action >= kPress && action <= kHold)
        callbacks[action] = callback;
}

HostLeds::HostLeds()
    : changeCount(0)
{
    memset(levels, 0, sizeof(levels));
}

void HostLeds::setLed(int idx, bool enabled, int brightness)
{
    if (idx < 0 || idx >= kCount)
        return;
    int level = enabled ? (brightness > 0 ? brightness : 1) : 0;
    if (levels[idx] != level)
    {
        levels[idx] = level;
        changeCount++;
    }
}

void HostEncoder::setAcceleration(int) {}

void HostEncoder::setResolution(int) {}

// ---------------------------------------------------------------- CRC

// CRC-32 (IEEE 802.3, reflected), the same as FastCRC32::crc32 on the device.
uint32_t HostCrcCalculator::calculate32bitCrc(const uint8_t* data, const uint16_t datalen)
{
    static uint32_t table[256];
    static bool tableReady = false;
    if (!tableReady)
    {
        for (uint32_t i = 0; i < 256; i++)
        {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        tableReady = true;
    }

    uint32_t crc = 0xFFFFFFFFu;
    for (uint16_t i = 0; i < datalen; i++)
        crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

// ---------------------------------------------------------------- Config

HostConfigManager::HostConfigManager()
    : homeFolders(false), midiBackendSetting("none")
{
    // Erased EEPROM reads as 0xFF.
    memset(memory, 0xFF, sizeof(memory));
}

namespace
{
// The whole of a small file, or "" with ok false.
std::string readTextFile(const std::string& path, bool& ok)
{
    std::string s;
    ok = false;
    FILE* f = fopen(path.c_str(), "rb");
    if (f == 0)
        return s;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        s.append(buf, n);
    fclose(f);
    ok = true;
    return s;
}
} // namespace

namespace
{
struct FolderInfo
{
    const char* name; // at the card's root
    const char* key;  // in the settings file
    const char* comment;
};

const FolderInfo kFolderInfo[kYiphopFolderCount] = {
    { "Projects", "folders.projects",
      "Projects folder: ~ or ~/... for the home folder, an absolute path, or empty for the data "
      "folder's own. The folders are read when yiphop starts." },
    { "Samples", "folders.samples",
      "Samples folder (where the sample browser's Samples leads), as above." },
    { "Export", "folders.export",
      "Export folder for rendered WAVs, as above; empty for Export inside the Projects folder." },
    { "Mod", "folders.mod",
      "Mod folder for MOD and IT files (import and IT export); empty for Mod inside the Projects "
      "folder." },
};

// MIDI: yiphop's own (the Tracker's MIDI settings are the midi.* lines).
const char kMidiBackendKey[] = "midiHost.backend";
const char kMidiBackendComment[] =
  "MIDI backend: none, loopback, net (Network MIDI 2.0), and coremidi on macOS or libmd on "
  "IRIX (yiphop --version lists this build's). --midi overrides it.";
const char kMidiPortKey[] = "midiHost.port";
const char kMidiPortComment[] =
  "MIDI port for coremidi and libmd: a port's name or part of it; empty for the default. "
  "--midi-port overrides it.";
const char kMidiNetKey[] = "midiHost.net";
const char kMidiNetComment[] =
  "Ports for the MIDI backend net: the UDP port to listen on and ADDRESS:PORT of hosts to "
  "invite, comma-separated (docs/MIDI.md); empty for 5673. --midi-port overrides it.";
} // namespace

// The settings file is text. With none, the image stays
// erased, as on a new Tracker, and the core writes its defaults.
void HostConfigManager::init(const std::string& path, bool home)
{
    textPath = path;
    homeFolders = home;
    setDefaultFolders();
    midiBackendSetting = "none";
    midiPortSetting = "";
    midiNetSetting = "";
    bool haveText;
    std::string text = readTextFile(textPath, haveText);
    if (!haveText)
        return;
    for (int i = 0; i < kYiphopFolderCount; i++)
        folders[i] = configTextString(text.c_str(), kFolderInfo[i].key, folders[i]);
    midiBackendSetting = configTextString(text.c_str(), kMidiBackendKey, midiBackendSetting);
    if (midiBackendSetting.empty())
        midiBackendSetting = "none";
    midiPortSetting = configTextString(text.c_str(), kMidiPortKey, midiPortSetting);
    // Before midiHost.net, midiHost.port was net's as well.
    const std::string missing = "?";
    midiNetSetting = configTextString(text.c_str(), kMidiNetKey, missing);
    if (midiNetSetting == missing)
    {
        midiNetSetting = "";
        if (midiBackendSetting == "net")
            midiNetSetting.swap(midiPortSetting);
    }
    configDefaultImage(memory, sizeof(memory));
    int bad = 0;
    configTextApply(text.c_str(), memory, &bad);
    if (bad > 0)
        yiphopLog("config: %s: %d lines not understood (ignored)", textPath.c_str(), bad);
}

// Writes the text through a temporary file, so a crash never leaves half
// of it.
void HostConfigManager::writeText()
{
    std::string tmp = textPath + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (f == 0)
    {
        yiphopLog("yiphop: cannot write %s\n", tmp.c_str());
        return;
    }
    std::string text = configTextFormat(memory);
    for (int i = 0; i < kYiphopFolderCount; i++)
    {
        text += "\n# ";
        text += kFolderInfo[i].comment;
        text += "\n";
        text += kFolderInfo[i].key;
        text += " = " + folders[i] + "\n";
    }
    text += std::string("\n# ") + kMidiBackendComment + "\n" + kMidiBackendKey + " = " +
            midiBackendSetting + "\n";
    text += std::string("\n# ") + kMidiPortComment + "\n" + kMidiPortKey + " = " +
            midiPortSetting + "\n";
    text += std::string("\n# ") + kMidiNetComment + "\n" + kMidiNetKey + " = " +
            midiNetSetting + "\n";
    bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    ok = fclose(f) == 0 && ok;
    if (!ok || rename(tmp.c_str(), textPath.c_str()) != 0)
    {
        yiphopLog("yiphop: cannot write %s\n", textPath.c_str());
        remove(tmp.c_str());
    }
}

void HostConfigManager::setMidiBackend(const std::string& backend)
{
    midiBackendSetting = backend;
    if (!textPath.empty())
        writeText();
}

void HostConfigManager::setMidiPort(const std::string& backend, const std::string& port)
{
    (backend == "net" ? midiNetSetting : midiPortSetting) = port;
    if (!textPath.empty())
        writeText();
}

void HostConfigManager::setDefaultFolders()
{
    for (int i = 0; i < kYiphopFolderCount; i++)
        folders[i] = "";
    if (homeFolders)
    {
        folders[kYiphopProjectsFolder] = "~/Documents/Y/Projects";
        folders[kYiphopSamplesFolder] = "~/Documents/Y/Samples";
        folders[kYiphopExportFolder] = "~/Documents/Y/Exports";
        folders[kYiphopModFolder] = "~/Documents/Y/MOD";
    }
}

bool HostConfigManager::readData(int address, void* data, int size)
{
    if (address < 0 || size < 0 || address + size > kSize)
        return false;
    memcpy(data, memory + address, (size_t)size);
    return true;
}

void HostConfigManager::writeData(int address, void* data, int size)
{
    if (address < 0 || size < 0 || address + size > kSize)
        return;
    memcpy(memory + address, data, (size_t)size);
    if (!textPath.empty())
        writeText();
}

// ---------------------------------------------------------------- Display

HostDisplayDriver::HostDisplayDriver()
    : ramG(new uint8_t[kRamGSize]),
      frameCount(0),
      shownList(0),
      renderer(NULL),
      recording(NULL),
      drawLists(false),
      screenUsed(false),
      changedCount(0)
{
    memset(ramG, 0, kRamGSize);
    memset(lists, 0, sizeof(lists));
    renderer = new Ft812Renderer(ramG, kRamGSize, HostPanel::kExtraCols, HostPanel::kExtraRows);
}

namespace
{
void write32(FILE* f, uint32_t v)
{
    unsigned char b[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16),
                           (unsigned char)(v >> 24) };
    fwrite(b, 1, 4, f);
}
} // namespace

bool HostDisplayDriver::startRecording(const char* path)
{
    recording = fopen(path, "wb");
    return recording != NULL;
}

void HostDisplayDriver::finishRecording()
{
    if (recording == NULL)
        return;
    fwrite("RAMG", 1, 4, recording);
    write32(recording, kRamGSize);
    fwrite(ramG, 1, kRamGSize, recording);
    fclose(recording);
    recording = NULL;
}

HostDisplayDriver::~HostDisplayDriver()
{
    delete renderer;
    delete[] ramG;
}

const uint32_t* HostDisplayDriver::renderFrame()
{
    // A Screen keeps its frame drawn.
    if (!screenUsed)
        renderer->render(lists[shownList], Ft812Renderer::kDisplayListWords);
    return renderer->pixels();
}

Screen* HostDisplayDriver::getScreen()
{
    if (drawLists || recording != NULL)
        return NULL;
    screenUsed = true;
    return renderer;
}

void HostDisplayDriver::presentScreen(const ScreenRect* boxes, uint8_t count)
{
    frameCount++;
    for (uint8_t i = 0; i < count; i++)
    {
        if (changedCount < kMaxChanged)
        {
            changed[changedCount++] = boxes[i];
            continue;
        }
        ScreenRect& r = changed[kMaxChanged - 1];
        if (boxes[i].x0 < r.x0) r.x0 = boxes[i].x0;
        if (boxes[i].y0 < r.y0) r.y0 = boxes[i].y0;
        if (boxes[i].x1 > r.x1) r.x1 = boxes[i].x1;
        if (boxes[i].y1 > r.y1) r.y1 = boxes[i].y1;
    }
}

int HostDisplayDriver::takeChanged(ScreenRect* out, int max)
{
    if (max <= 0)
        return 0;
    if (!screenUsed)
    {
        ScreenRect all = { 0, 0, Ft812Renderer::kWidth, Ft812Renderer::kHeight };
        out[0] = all;
        return 1;
    }
    int n = 0;
    for (int i = 0; i < changedCount; i++)
    {
        if (n < max)
        {
            out[n++] = changed[i];
            continue;
        }
        ScreenRect& r = out[max - 1];
        if (changed[i].x0 < r.x0) r.x0 = changed[i].x0;
        if (changed[i].y0 < r.y0) r.y0 = changed[i].y0;
        if (changed[i].x1 > r.x1) r.x1 = changed[i].x1;
        if (changed[i].y1 > r.y1) r.y1 = changed[i].y1;
    }
    changedCount = 0;
    return n;
}

void HostDisplayDriver::getImgProps(uint32_t& addr, uint32_t& width, uint32_t& height)
{
    addr = 0;
    width = 0;
    height = 0;
}

void HostDisplayDriver::writeDataRAMG(const uint8_t* imgData, uint32_t dataSize, uint32_t destAddress)
{
    if (destAddress < kRamGSize && dataSize <= kRamGSize - destAddress)
        memcpy(ramG + destAddress, imgData, dataSize);
}

void HostDisplayDriver::writeFontRAMG(const uint8_t* imgData, uint32_t dataSize, uint32_t destAddress)
{
    writeDataRAMG(imgData, dataSize, destAddress);
}

void HostDisplayDriver::readDataRAMG(uint8_t* imgData, uint32_t dataSize, uint32_t sourceAddress)
{
    if (sourceAddress < kRamGSize && dataSize <= kRamGSize - sourceAddress)
        memcpy(imgData, ramG + sourceAddress, dataSize);
    else
        memset(imgData, 0, dataSize);
}

void HostDisplayDriver::readBackDataRAMG(uint8_t* imgData, uint32_t dataSize, uint32_t sourceAddress)
{
    readDataRAMG(imgData, dataSize, sourceAddress);
}

void HostDisplayDriver::writeDisplayList(uint32_t offset, const uint32_t* words, uint32_t count)
{
    uint32_t first = offset / 4;
    if (first >= Ft812Renderer::kDisplayListWords)
        return;
    if (count > Ft812Renderer::kDisplayListWords - first)
        count = Ft812Renderer::kDisplayListWords - first;
    memcpy(&lists[shownList ^ 1][first], words, count * 4);
}

void HostDisplayDriver::swapDisplayList()
{
    shownList ^= 1;
    frameCount++;
    renderer->track(lists[shownList], Ft812Renderer::kDisplayListWords);
    if (recording != NULL)
    {
        fwrite("LIST", 1, 4, recording);
        write32(recording, Ft812Renderer::kDisplayListWords);
        for (uint32_t i = 0; i < Ft812Renderer::kDisplayListWords; i++)
            write32(recording, lists[shownList][i]);
    }
}

// ---------------------------------------------------------------- Platform

// The firmware's input entry points (core/source/mtActions.cpp).
void onButtonPush(uint8_t n);
void onButtonRelease(uint8_t n);
void onButtonHold(uint8_t n);
void onPadPush(uint8_t n);
void onPadRelease(uint8_t n);
void onPadHold(uint8_t n);

HostPlatform::HostPlatform()
    : buttons(onButtonPush, onButtonRelease, onButtonHold),
      pads(onPadPush, onPadRelease, onPadHold)
{
    systemInfo.buildId = yiphopGitInfo;
}

namespace
{
// For yiphopFolders.h: the texts Config > System > Folders shows.
const char* shownFolders[kYiphopFolderCount] = { "", "", "", "" };
const char* shownSettingsFile = "";

// path with the home folder as "~".
std::string withTilde(const std::string& path)
{
    const char* home = getenv("HOME");
    size_t n = home != 0 ? strlen(home) : 0;
    if (n > 1 && path.compare(0, n, home) == 0 && (path.size() == n || path[n] == '/'))
        return "~" + path.substr(n);
    return path;
}
}

bool HostPlatform::init(const char* dataDir, const char* configPath, bool homeFolders)
{
    if (!fileSystem.init(dataDir))
        return false;
    configManager.init(configPath != 0 ? std::string(configPath)
                                       : std::string(fileSystem.getRoot()) + "/.config.set",
                       homeFolders);
    settingsFileText = withTilde(configManager.path());
    shownSettingsFile = settingsFileText.c_str();
    applyFolders();
    uartMidi.setTimer(&timer);
    timer.setMidi(&uartMidi);
    return true;
}

namespace
{
// A folder setting as a path on this machine: "" for none (the data
// folder's own), or "" with a log line if it can't be used.
std::string folderPath(const char* name, const std::string& setting)
{
    if (setting.empty())
        return "";
    std::string p = setting;
    if (p == "~" || p.compare(0, 2, "~/") == 0)
    {
        const char* home = getenv("HOME");
        if (home == 0 || home[0] != '/')
        {
            yiphopLog("yiphop: %s folder %s: no home folder, using the data folder's",
                      name, setting.c_str());
            return "";
        }
        p = std::string(home) + p.substr(1);
    }
    if (p[0] != '/')
    {
        yiphopLog("yiphop: %s folder %s is not an absolute path, using the data folder's",
                  name, setting.c_str());
        return "";
    }
    struct stat st;
    if (stat(p.c_str(), &st) != 0)
    {
        // Create it and any missing folders above it (~/Documents may not
        // exist, on IRIX for one).
        for (size_t i = 1; i <= p.size(); i++)
        {
            if (i == p.size() || p[i] == '/')
                mkdir(p.substr(0, i).c_str(), 0755);
        }
        if (stat(p.c_str(), &st) == 0)
            yiphopLog("yiphop: created the %s folder %s", name, p.c_str());
    }
    if (stat(p.c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
    {
        yiphopLog("yiphop: %s folder %s cannot be used, using the data folder's", name,
                  p.c_str());
        return "";
    }
    return p;
}
} // namespace

void HostPlatform::applyFolders()
{
    std::string projects = folderPath("Projects", configManager.folder(kYiphopProjectsFolder));
    for (int i = 0; i < kYiphopFolderCount; i++)
    {
        const std::string& setting = configManager.folder(i);
        std::string dir;
        if (i == kYiphopProjectsFolder)
            dir = projects;
        else if (!setting.empty())
            dir = folderPath(kFolderInfo[i].name, setting);
        // Export and Mod not set: inside the Projects folder (created when
        // first written), or the data folder's own.
        if (dir.empty() && (i == kYiphopExportFolder || i == kYiphopModFolder) && !projects.empty())
            dir = projects + "/" + kFolderInfo[i].name;
        fileSystem.setMount(kFolderInfo[i].name, dir);
        shownFolders[i] = folderText((YiphopFolder)i);
    }
    SdPaths::resetCache();
}

const char* HostPlatform::folderText(YiphopFolder which)
{
    const std::string& s = configManager.folder(which);
    std::string& out = folderTexts[which];
    if (!s.empty())
        out = s;
    else if (which == kYiphopExportFolder || which == kYiphopModFolder)
        out = "In Projects";
    else
        out = "Data folder";
    return out.c_str();
}

const char** yiphopFolderText(YiphopFolder which)
{
    return &shownFolders[which];
}

const char** yiphopSettingsFileText()
{
    return &shownSettingsFile;
}

void HostPlatform::update()
{
    // Reading the clock moves virtual time (offline renders), so only read it
    // while a hold timer is running.
    if (buttons.anyDown() || pads.anyDown())
    {
        uint32_t now = timer.millis();
        buttons.update(now);
        pads.update(now);
    }
}

void HostPlatform::resetMCU()
{
    yiphopLog("yiphop: restart requested, exiting\n");
    exit(0);
}
