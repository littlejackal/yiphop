// yiphop desktop entry point.
//
//   yiphop [options]; help() below is the user-facing list (--help).
//
// --data-dir  folder that stands in for the Tracker's SD card; always wins.
//             Without it: ~/.yiphop (created if needed)
// --seconds   exit after N seconds (for automated smoke tests)
// --screenshot  on exit, render the frame on screen and write it as PNG
// --record-frames  record the shown display lists and RAM_G for src/tools/replay_frames.cpp
// --video, --audio  the window and sound backends (HostBackends.h)
// --headless  no window, --video none (implied by --render)
// --scale N   window magnification (default 1; the window has a fixed size)
// --no-panel  no key panel under the screen
// --no-audio  --audio none (runs without a window never have sound)
// --audio-latency MS  audio kept queued ahead; overrides Config > System >
//                     Audio latency (default 40)
// --input-script FILE  timed button/pad/encoder input for tests (HostScript.h)
// --midi-log FILE      every MIDI byte in and out, with times ("-": stdout)
// --render    export the open project to WAV the way the Tracker's Export
//             menu does, then exit. Runs on virtual time, so the same project
//             gives the same files on every run.
// --project   with --render: first open Projects/NAME through the Tracker's
//             normal Open path (which also converts older instrument files)

#include "yiphopLog.h"
#include "HostCrash.h"
#include "HostClock.h"
#include "OemData.h"
#include <sys/utsname.h>
#include "AudioStream.h"
#include "HostPlatform.h"
#include "PngWriter.h"
#include "HostAudio.h"
#include "HostAudioThread.h"
#include "configEditor/configMenu.h"
#include "masterParams/masterParams.h"
#include "HostFloat.h"
#include "interruptsControl.h"
#include "HostBackends.h"
#include "HostInput.h"
#include "HostPanel.h"
#include "HostScript.h"
#include "HostMidiDevices.h"
#include "HostTestInput.h"
#include "HostKeyMap.h"
#include "HostWindow.h"
#include "Tracker.h"
#include "display.h"
#include "displayBench.h"
#include "FT812Trace.h"
#include "fileManager.h"
#include "mtAudioExport.h"
#include "mtConfig.h"
#include "mtStructs.h"

#include <sys/resource.h>
#if defined(__sgi)
#include <sgidefs.h> // _MIPS_SIM, _ABIN32 for --version
#endif
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/time.h>
#include <unistd.h>

// Written by tools/buildinfo.sh at every link: "branch@commit" ("+" when
// modified), the time, and user@host.
extern "C" const char yiphopGitInfo[];
extern "C" const char yiphopBuildDate[];
extern "C" const char yiphopBuildWhere[];

namespace
{

const int kSampleRate = 44100;

void usage()
{
    yiphopLog("usage: yiphop [options]    (yiphop --help lists them)\n");
}

void version()
{
    printf("yiphop %d.%d.%d (%s)\n", PRODUCT_VER_1, PRODUCT_VER_2, PRODUCT_VER_3, yiphopGitInfo);
}

// --about: what yiphop is, what it aims for, and how far along it is.
void about()
{
    version();
    printf("\n"
           "yiphop is a free music tracker for SGI IRIX 6.5, built from the source of\n"
           "the Polyend Tracker Community Edition. It is not affiliated with Polyend.\n"
           "\n"
           "Goal\n"
           "  Parity with the original Tracker, in sound and in workflow: the same\n"
           "  screens, buttons and steps, the same audio from the same project, and\n"
           "  project, pattern and instrument files the Tracker itself can open.\n"
           "  Slight visual differences are fine. The Tracker+ and Tracker Mini, and\n"
           "  hardware features (radio, USB, firmware update, battery), are out of\n"
           "  scope.\n"
           "\n"
           "State: an early build for testers\n"
           "  - Runs on IRIX (Octane and Tezro first, O2 later) in an X11 window,\n"
           "    with sound through the IRIX audio library. Also builds on macOS for\n"
           "    development.\n"
           "  - Opens, plays, edits, saves and exports Tracker projects. Exports of\n"
           "    test projects match the hardware's closely, some bit for bit; the\n"
           "    reverb and a few tracks still differ.\n"
           "  - Expect bugs. Back up projects before opening them here.\n"
           "\n"
           "Reports\n"
           "  yiphop keeps a log in the data folder, in Logs/ (yiphop.log for\n"
           "  this run, yiphop.log.1 for the one before); a crash adds a crash-*.txt\n"
           "  report there and, where allowed, a core file. Send those files with a\n"
           "  description of what you did.\n");
}

// The compiler, as its own macros give it.
std::string compilerName()
{
    char buf[96];
#if defined(__clang__)
    snprintf(buf, sizeof buf, "clang %s", __clang_version__);
#elif defined(__GNUC__)
    snprintf(buf, sizeof buf, "gcc %d.%d.%d", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#elif defined(_COMPILER_VERSION)
    // MIPSpro: 744 for 7.4.4.
    snprintf(buf, sizeof buf, "MIPSpro %d.%d.%d", _COMPILER_VERSION / 100,
             _COMPILER_VERSION / 10 % 10, _COMPILER_VERSION % 10);
#else
    snprintf(buf, sizeof buf, "unknown compiler");
#endif
    return buf;
}

// CPUs online, for the log.
long hostCpuCount()
{
#if defined(_SC_NPROC_ONLN)
    return sysconf(_SC_NPROC_ONLN); // IRIX
#elif defined(_SC_NPROCESSORS_ONLN)
    return sysconf(_SC_NPROCESSORS_ONLN);
#else
    return -1;
#endif
}

// The CPU and ABI the binary was built for.
const char* targetName()
{
#if defined(__aarch64__) || defined(__arm64__)
    return "arm64";
#elif defined(__x86_64__)
    return "x86_64";
#elif defined(__mips) && defined(_MIPS_SIM) && defined(_ABIN32) && _MIPS_SIM == _ABIN32
    return "mips n32";
#elif defined(__mips) && defined(_MIPS_SIM) && defined(_ABI64) && _MIPS_SIM == _ABI64
    return "mips 64";
#elif defined(__mips)
    return "mips";
#else
    return "unknown CPU";
#endif
}

// "sdl (default), x11, none"
template <class Backend>
std::string backendList(const Backend* table)
{
    std::string list;
    for (const Backend* b = table; b->name != 0; b++)
    {
        if (!list.empty())
            list += ", ";
        list += b->name;
        if (b == table)
            list += " (default)";
    }
    return list;
}

// --version: the version line, then how and when this binary was built.
void fullVersion()
{
    version();
    printf("built %s %s with %s, for %s (%s-endian, %d-bit pointers)\n", yiphopBuildWhere,
           yiphopBuildDate,
           compilerName().c_str(), targetName(), YIPHOP_LITTLE_ENDIAN ? "little" : "big",
           (int)(sizeof(void*) * 8));
    printf("video: %s\naudio: %s\nmidi: %s\n", backendList(hostWindowBackends).c_str(),
           backendList(hostAudioBackends).c_str(), backendList(hostMidiBackends).c_str());
}

void help()
{
    version();
    printf("A music tracker for SGI IRIX, based on the Polyend Tracker Community Edition.\n"
           "\n"
           "usage: yiphop [options]\n"
           "\n"
           "Data\n"
           "  --data-dir PATH       folder that stands in for the Tracker's SD card\n"
           "                        (default: ~/.yiphop). Created with its System\n"
           "                        files if it does not exist.\n"
           "                        Your home folder also shows as Home in the browsers.\n"
           "  --config FILE         settings file, plain text (default:\n"
           "                        .config.set in the data folder)\n"
           "  --keys FILE           keyboard map (default: .config.kbd in the data\n"
           "                        folder, written with the default keys if missing)\n"
           "\n"
           "Window\n"
           "  --video NAME          window backend: %s\n"
           "  --headless            no window (--video none); for scripts and screenshots;\n"
           "                        silent unless --audio names a backend\n"
           "  --scale N             window magnification (default 1; the window has a fixed size)\n"
           "  --no-panel            the screen only, without the key panel\n"
           "\n"
           "Sound (with a window, or headless when --audio is given)\n"
           "  --audio NAME          sound backend: %s\n"
           "  --no-audio            no sound (--audio none)\n"
           "  --audio-latency MS    sound kept queued ahead, for this run (default: the\n"
           "                        Config > System > Audio latency setting, 40 ms)\n"
           "\n"
           "MIDI\n"
           "  --midi NAME           MIDI backend: %s\n"
           "                        (loopback: what goes out comes back in, for tests)\n"
           "  --midi-port NAME      coremidi: also connect to the MIDI ports whose names\n"
           "                        contain NAME (an interface, the IAC bus, ...);\n"
           "                        yiphop is always a source and destination called\n"
           "                        \"yiphop\" for other apps\n"
           "                        libmd: the interface whose name contains NAME\n"
           "                        (default: libmd's default interface)\n"
           "                        net (Network MIDI 2.0): PORT to listen on (default\n"
           "                        5673, 0 for none) and ADDRESS:PORT of hosts to\n"
           "                        invite, comma-separated\n"
           "\n"
           "Testing\n"
           "  --input-script FILE   timed button, pad, encoder and MIDI input\n"
           "  --audio-in FILE       the recorder hears this WAV (16-bit, 44.1 kHz) instead\n"
           "                        of the sound input: a second of silence, then the\n"
           "                        file over and over\n"
           "  --midi-log FILE       write every MIDI message in and out (- for stdout)\n"
           "  --seconds N           quit after N seconds\n"
           "  --screenshot FILE     on quit, save the screen (and panel) as a PNG\n"
           "  --record-frames FILE  record display lists (for the frame test tool)\n"
           "                        (implies --draw lists)\n"
           "  --draw lists          compose display lists and render whole frames, as\n"
           "                        for the FT812 (default: draw straight into the\n"
           "                        frame, only where it changed)\n"
           "  --redraw-all          draw straight, but the whole screen every frame\n"
           "  --virtual-time        time moves 1 ms per main-loop pass, not by the clock:\n"
           "                        scripted runs give the same screens every time\n"
           "\n"
           "Export (no window; runs on virtual time, so output is repeatable)\n"
           "  --render song|stems   export the open project to WAV, as the Export menu\n"
           "                        does, then quit\n"
           "  --project NAME        open Projects/NAME at start (with --render: first)\n"
           "\n"
           "  -h, --help            this help\n"
           "  --about               what yiphop is, its goal and how far along it is\n"
           "  --version             version, branch@commit (+ if modified), build date,\n"
           "                        compiler, target and backends\n"
           "\n"
           "Environment\n"
           "  YIPHOP_TIMING=1       print once a second where the main loop's time goes\n"
           "  YIPHOP_AUDIO_DEBUG=1  print audio input state and level\n"
           "  YIPHOP_TRACE=1        print file manager states during --render\n"
           "  YIPHOP_NO_SHM=1       X11: draw without the shared-memory extension\n"
           "  YIPHOP_COVER=1        print \"direct ID\" for each control drawn through\n"
           "                        Canvas (which ported controls a screen shows)\n"
           "  YIPHOP_BENCH=1        at exit, print a \"bench\" line of display work\n"
           "                        (counts and times)\n"
           "  YIPHOP_FT812=1        at exit, count the FT812 API calls each control\n"
           "                        made (what still draws through display lists)\n"
           "  YIPHOP_LOG=0          no log file (DATA/Logs/yiphop.log)\n"
           "  YIPHOP_CRASH_TEST=1   crash at start, to test the crash report\n",
           backendList(hostWindowBackends).c_str(),
           backendList(hostAudioBackends).c_str(), backendList(hostMidiBackends).c_str());
}

// ~/.yiphop; created at start if it does not exist (hostSetUpDataFolder).
std::string defaultDataDir()
{
    const char* home = getenv("HOME");
    return std::string(home ? home : ".") + "/.yiphop";
}

// Startup on virtual time: long enough for the start screen to finish and the
// Workspace project to load.
const uint64_t kRenderStartDelayUs = 5000000;
// Wall-clock accounting for the window loop (YIPHOP_TIMING=1).
class LoopTiming
{
  public:
    enum Part { kEvents, kTracker, kAudio, kRender, kPanel, kPresent, kSleep, kOther, kParts };

    explicit LoopTiming(bool on)
        : enabled(on), events(0), blocks(0), dry(0), frames(0), loops(0), maxLoopUs(0)
    {
        last = loopStart = reportStart = nowUs();
        for (int i = 0; i < kParts; i++)
            us[i] = 0;
    }

    void mark(Part part)
    {
        if (!enabled)
            return;
        uint64_t t = nowUs();
        us[part] += t - last;
        last = t;
    }

    void report()
    {
        if (!enabled)
            return;
        loops++;
        uint64_t t = nowUs();
        if (t - loopStart > maxLoopUs)
            maxLoopUs = t - loopStart;
        loopStart = t;
        if (t - reportStart < 1000000)
            return;
        static const char* const names[kParts] = { "events", "tracker", "audio", "render", "panel", "present", "sleep", "other" };
        char line[512];
        int n = snprintf(line, sizeof(line),
                         "timing: %u loops (max %.1f ms), %u frames, %u blocks (%u dry), %u events |",
                         loops, maxLoopUs / 1000.0, frames, blocks, dry, events);
        for (int i = 0; i < kParts && n < (int)sizeof(line); i++)
            n += snprintf(line + n, sizeof(line) - n, " %s %.0f", names[i], us[i] / 1000.0);
        if (n < (int)sizeof(line))
            n += snprintf(line + n, sizeof(line) - n, " ms");
        // With the audio thread: the longest the audio had to wait for the
        // main loop (the Tracker's own logic holds the lock).
        if (HostAudioThread::running() && n < (int)sizeof(line))
            n += snprintf(line + n, sizeof(line) - n, " | lock held max %.1f ms",
                          HostAudioThread::takeLongestHoldUs() / 1000.0);
        yiphopLog("%s\n", line);
        for (int i = 0; i < kParts; i++)
            us[i] = 0;
        events = blocks = dry = frames = loops = 0;
        maxLoopUs = 0;
        reportStart = t;
    }

    bool enabled;
    uint32_t events, blocks, dry, frames, loops;

    static uint64_t nowUs()
    {
        return hostClockUs();
    }

  private:
    uint64_t us[kParts];
    uint64_t last, loopStart, reportStart, maxLoopUs;
};

// Before exiting: the Tracker autosaves the project to Workspace/ every 10 s
// and the config 5 s after a change, so edits from the last few seconds
// would be lost. Finish whatever file operation is running (a load, say),
// then save both now.
// YIPHOP_BENCH=1: at exit, one line of what the display did (tests/bench.sh).
uint64_t benchClock()
{
    return hostClockUs();
}

Ft812Renderer* benchRenderer = 0;
uint32_t benchFrames = 0; // new frames rendered (shown, with a window)

void benchReport()
{
    using namespace displayBench;
    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
    const uint64_t userUs = (uint64_t)usage.ru_utime.tv_sec * 1000000u + usage.ru_utime.tv_usec;
    const uint64_t sysUs = (uint64_t)usage.ru_stime.tv_sec * 1000000u + usage.ru_stime.tv_usec;
    yiphopLog("bench frames=%lu composed=%lu lists_built=%lu controls_direct=%lu"
            " controls_lists=%lu pixels_composed=%.0f pixel_writes=%.0f ft812_calls=%lu"
            " draw_us=%.0f display_us=%.0f build_us=%.0f compose_us=%.0f measure_us=%.0f render_us=%.0f"
            " present_us=%.0f"
            " cpu_user_us=%.0f cpu_sys_us=%.0f\n",
            (unsigned long)benchFrames, (unsigned long)framesComposed, (unsigned long)listsBuilt,
            (unsigned long)controlsDirect, (unsigned long)controlsFromLists,
            (double)pixelsComposed, benchRenderer ? (double)benchRenderer->pixelWrites : 0.0,
            (unsigned long)ft812Trace::total,
            (double)(stageUs[kDisplay] + stageUs[kRender] + stageUs[kPresent]),
            (double)stageUs[kDisplay], (double)stageUs[kBuild],
            (double)stageUs[kCompose], (double)stageUs[kMeasure], (double)stageUs[kRender],
            (double)stageUs[kPresent],
            (double)userUs, (double)sysUs);
}

void saveOnQuit(HostPlatform& platform, Tracker* tracker, bool virtualTime)
{
    const uint32_t kLimitMs = 15000;
    Timer* timer = platform.getTimer();
    uint32_t start = timer->millis();
    bool saved = false;
    while (!(saved = newFileManager.flushWorkspaceSave()))
    {
        if (timer->millis() - start > kLimitMs)
            break;
        platform.update();
        tracker->update();
        if (virtualTime)
            platform.getHostTimer().advanceUs(1000);
        else
            usleep(1000);
    }
    if (!saved)
        yiphopLog("yiphop: a file operation did not finish; the project was not saved\n");
    updateConfig(true);
}

// Give up on a render that has not finished after this much virtual time.
const uint64_t kRenderTimeoutUs = 4ull * 3600 * 1000000;

int render(HostPlatform& platform, Tracker* tracker, uint8_t mode, const char* projectName)
{
    HostTimer& timer = platform.getHostTimer();
    uint64_t elapsedUs = 0;
    uint64_t readyAtUs = kRenderStartDelayUs;
    bool opening = projectName != 0;
    bool started = false;
    static char projectsPath[] = "/Projects";
    static char nameBuf[64];
    if (projectName != 0)
        snprintf(nameBuf, sizeof nameBuf, "%s", projectName);

    while (elapsedUs < kRenderTimeoutUs)
    {
        platform.update();
        tracker->update();
        timer.advanceUs(1000);
        elapsedUs += 1000;

        if (getenv("YIPHOP_TRACE"))
        {
            static int lastStatus = -1;
            int st = newFileManager.getStatus();
            if (st != lastStatus)
                yiphopLog("[%7.3f s] file manager status %d\n", (double)elapsedUs / 1e6, st);
            lastStatus = st;
        }

        if (!started)
        {
            // Opening a project runs as several file manager operations in a
            // row, so wait for it to stay idle for a whole second.
            if (newFileManager.getStatus() != fmIdle)
            {
                if (readyAtUs < elapsedUs + 1000000)
                    readyAtUs = elapsedUs + 1000000;
                continue;
            }
            if (elapsedUs < readyAtUs)
                continue;
            if (opening)
            {
                if (!newFileManager.openProject(projectsPath, nameBuf))
                {
                    yiphopLog("yiphop: cannot open project \"%s\"\n", nameBuf);
                    return 1;
                }
                opening = false;
                readyAtUs = elapsedUs + 1000; // wait for the load to finish
                continue;
            }
            {
                started = newFileManager.exportSound(mode);
                if (started)
                {
                    yiphopLog("yiphop: rendering \"%s\"\n", newFileManager.getCurrentProjectName());
                    if (getenv("YIPHOP_TRACE"))
                    {
                        int active = 0;
                        for (int i = 0; i < kSampleInstrumentsCount; i++)
                            if (mtProject.instrument[i].isActive)
                                active++;
                        yiphopLog("  instruments active %d, sample memory used %u, %d\n",
                                active, (unsigned)mtProject.used_memory, 0);
                    }
                }
            }
            continue;
        }

        // The interface clears the file manager's "export finished" status as
        // soon as it shows its popup, so watch the exporter itself.
        uint8_t status = newFileManager.getStatus();
        if (status >= fmError && status != fmExportSoundEnd)
        {
            yiphopLog("yiphop: render failed, file manager status %u\n", status);
            return 1;
        }
        if (exporter.getStatus() == mtAudioExport::statusIdle)
        {
            yiphopLog("yiphop: render finished after %.1f s of virtual time\n",
                    (double)elapsedUs / 1e6);
            return 0;
        }
    }
    yiphopLog("yiphop: render timed out\n");
    return 1;
}

} // namespace

// One pass of the sound output: follow the latency setting and the
// recorder's input, then render and queue as many blocks as the output has
// room for. Called by the audio thread with the audio lock held, or by the
// main loop when there is no thread.
struct AudioOutput
{
    HostAudio* audio;
    HostTestInput* testInput; // --audio-in: instead of audio's input; else 0
    Tracker* tracker;
    HostPlatform* platform;
    int latencyMs;
    bool latencyFromFlag;
    bool inputOpen;
    bool inputWanted;
    volatile uint32_t blocks; // rendered so far (YIPHOP_TIMING reads it)
    volatile uint32_t dry;    // passes that found the output's queue empty
    bool skipDry;             // the pass after a latency change: the queue's
                              // target moved, so "empty" cannot be told
};

// The counters have one writer (the pass); the main loop only reads them
// for YIPHOP_TIMING, so a stale value costs nothing.

// Before a block is rendered: when it will be heard (HostMidi.h).
static void beginMidiBlock(HostPlatform& platform, uint64_t heardUs, uint32_t latencyUs)
{
    platform.getHostTimer().beginBlock();
    platform.getHostMidi().beginBlock(heardUs, latencyUs);
}

// Opens and closes the recorder's input as the Tracker asks for it
// (HostCodec::setInputActive). One try per time it asks, so a missing input
// does not retry (and report) on every pass. audio is 0 without sound.
static void followInput(AudioOutput& pass)
{
    bool wantInput = pass.platform->getHostCodec().isInputActive();
    if (wantInput && !pass.inputWanted)
    {
        if (pass.testInput != 0)
        {
            pass.testInput->start();
            pass.inputOpen = true;
        }
        else
            pass.inputOpen = pass.audio != 0 && pass.audio->openInput();
    }
    else if (!wantInput && pass.inputWanted)
    {
        if (pass.testInput == 0 && pass.audio != 0)
            pass.audio->closeInput();
        pass.inputOpen = false;
        pass.tracker->updateInputAudioBuffers(0, AUDIO_BLOCK_SAMPLES);
    }
    pass.inputWanted = wantInput;
}

// The input for the block about to be rendered.
static void feedInput(AudioOutput& pass)
{
    static int16_t inputFrames[AUDIO_BLOCK_SAMPLES * 2];
    if (!pass.inputOpen)
        return;
    bool got = true;
    if (pass.testInput != 0)
        pass.testInput->read(inputFrames, AUDIO_BLOCK_SAMPLES);
    else
        got = pass.audio->readInput(inputFrames, AUDIO_BLOCK_SAMPLES);
    pass.tracker->updateInputAudioBuffers(got ? inputFrames : 0, AUDIO_BLOCK_SAMPLES);
}

static void runAudioPass(void* context)
{
    AudioOutput& pass = *(AudioOutput*)context;
    static int16_t left[AUDIO_BLOCK_SAMPLES];
    static int16_t right[AUDIO_BLOCK_SAMPLES];
    static int16_t interleaved[AUDIO_BLOCK_SAMPLES * 2];
    HostAudio* audio = pass.audio;
    Tracker* tracker = pass.tracker;

    // Follow Config > System > Audio latency unless the flag set it.
    uint8_t latencyIndex = mtConfig.general.audioLatency;
    if (!pass.latencyFromFlag && latencyIndex < audioLatencyCount &&
        audioLatencyValues[latencyIndex] != pass.latencyMs)
    {
        pass.latencyMs = audioLatencyValues[latencyIndex];
        audio->setLatency(pass.latencyMs);
        pass.platform->getHostMidi().resetBlocks();
        pass.skipDry = true;
        yiphopLog("audio: latency %d ms (Config)", pass.latencyMs);
    }

    // Follow Config > System > Volume affects.
    HostCodec& codec = pass.platform->getHostCodec();
    if (mtConfig.general.volumeTarget != codec.volumeTarget())
        codec.setVolumeTarget(mtConfig.general.volumeTarget);
    int32_t gain = codec.outputGain();

    followInput(pass);

    int room = audio->room();
    // An empty queue: the output ran dry since the last pass (a dropout;
    // not before the first block).
    if (pass.skipDry)
        pass.skipDry = false;
    else if (pass.blocks != 0 && room >= (int)((int64_t)kSampleRate * pass.latencyMs / 1000) - AUDIO_BLOCK_SAMPLES / 2)
        pass.dry = pass.dry + 1;
    for (; room >= AUDIO_BLOCK_SAMPLES; room -= AUDIO_BLOCK_SAMPLES)
    {
        feedInput(pass);
        // Heard once what is queued before it has played.
        int64_t queued = (int64_t)kSampleRate * pass.latencyMs / 1000 - room;
        beginMidiBlock(*pass.platform,
                       pass.platform->getHostTimer().nowUs() +
                         (queued > 0 ? (uint64_t)queued * 1000000 / kSampleRate : 0),
                       (uint32_t)pass.latencyMs * 1000);
        tracker->updateAudioBuffers(left, right, AUDIO_BLOCK_SAMPLES);
        pass.platform->getHostMidi().endBlock();
        if (gain == 65536)
        {
            for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++)
            {
                interleaved[2 * i] = left[i];
                interleaved[2 * i + 1] = right[i];
            }
        }
        else
        {
            // Master volume on yiphop's own output (up to +12 dB: clip).
            for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++)
            {
                int32_t l = (int32_t)(((int64_t)left[i] * gain) >> 16);
                int32_t r = (int32_t)(((int64_t)right[i] * gain) >> 16);
                interleaved[2 * i] = (int16_t)(l > 32767 ? 32767 : (l < -32768 ? -32768 : l));
                interleaved[2 * i + 1] = (int16_t)(r > 32767 ? 32767 : (r < -32768 ? -32768 : r));
            }
        }
        audio->write(interleaved, AUDIO_BLOCK_SAMPLES);
        pass.blocks = pass.blocks + 1;
    }
}

// Lets a window lend its image to the renderer (HostWindow::setFrameTarget).
class RendererFrameTarget : public HostFrameTarget
{
  public:
    explicit RendererFrameTarget(Ft812Renderer& r) : renderer(r) {}
    virtual bool attachFrame(uint32_t* pixels, int stride, int rows)
    {
        return renderer.attachFrame(pixels, stride, rows);
    }
    virtual const uint32_t* detachFrame() { return renderer.detachFrame(); }

  private:
    Ft812Renderer& renderer;
};

// Saves the screen as a PNG; with a panel (a window shows it), that too.
static bool saveScreenshot(HostDisplayDriver& display, HostPanel* panel, const char* path)
{
    const uint32_t* pixels = display.renderFrame();
    int cols = Ft812Renderer::kWidth, rows = Ft812Renderer::kHeight;
    if (panel != 0)
    {
        panel->draw(display.getRenderer());
        cols += HostPanel::kExtraCols;
        rows += HostPanel::kExtraRows;
    }
    if (!writePng(path, pixels, cols, rows, display.getRenderer().frameWidth(),
                  display.getRenderer().swapsRedBlue()))
    {
        yiphopLog("yiphop: cannot write %s\n", path);
        return false;
    }
    return true;
}

int main(int argc, char** argv)
{
    hostFlushDenormals();
    std::string dataDir = defaultDataDir();
    bool dataDirGiven = false;
    long maxSeconds = -1;
    int renderMode = -1;
    const char* projectName = 0;
    const char* screenshot = 0;
    const char* recordFrames = 0;
    const char* configPath = 0;
    const char* keysPath = 0;
    const char* inputScript = 0;
    const char* audioIn = 0;
    const char* midiLog = 0;
    const char* midiName = 0; // --midi; else the settings file's
    const char* midiPort = 0; // --midi-port; likewise
    const char* stressProject = 0;
    const char* midiProject = 0;
    const char* testProject = 0;
    bool fixedQuiet = false;
    bool virtualTime = false;
    const char* videoName = hostWindowBackends[0].name;
    const char* audioName = hostAudioBackends[0].name;
    bool audioFromFlag = false;
    bool showPanel = true;
    int audioLatencyMs = audioLatencyValues[audioLatencyDefault];
    bool latencyFromFlag = false;
    int scale = 1;
    bool drawLists = false;
    bool redrawAll = false;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            help();
            return 0;
        }
        else if (strcmp(argv[i], "--about") == 0)
        {
            about();
            return 0;
        }
        else if (strcmp(argv[i], "--version") == 0)
        {
            fullVersion();
            return 0;
        }
        else if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc)
        {
            dataDir = argv[++i];
            dataDirGiven = true;
        }
        else if (strcmp(argv[i], "--config") == 0 && i + 1 < argc)
        {
            configPath = argv[++i];
        }
        else if (strcmp(argv[i], "--keys") == 0 && i + 1 < argc)
        {
            keysPath = argv[++i];
        }
        else if (strcmp(argv[i], "--seconds") == 0 && i + 1 < argc)
        {
            maxSeconds = atol(argv[++i]);
        }
        else if (strcmp(argv[i], "--no-panel") == 0)
        {
            showPanel = false;
        }
        // Undocumented: a line of context under "Build:" in the key panel.
        else if ((strcmp(argv[i], "--uidbgtext") == 0 || strcmp(argv[i], "--uidbgtxt") == 0) &&
                 i + 1 < argc)
        {
            HostPanel::setDebugText(argv[++i]);
        }
        // Undocumented, for profiling: the stress project, and keeping it quiet.
        else if (strcmp(argv[i], "--make-stress-project") == 0 && i + 1 < argc)
        {
            stressProject = argv[++i];
        }
        // Undocumented in --help: the MIDI test project (docs/MIDI.md).
        else if (strcmp(argv[i], "--make-midi-project") == 0 && i + 1 < argc)
        {
            midiProject = argv[++i];
        }
        // Undocumented in --help: the test project (docs/TESTING.md).
        else if (strcmp(argv[i], "--make-test-project") == 0 && i + 1 < argc)
        {
            testProject = argv[++i];
        }
        else if (strcmp(argv[i], "--prjdbgfixvol") == 0)
        {
            fixedQuiet = true;
        }
        else if (strcmp(argv[i], "--no-audio") == 0)
        {
            audioName = "none";
        }
        else if (strcmp(argv[i], "--audio-latency") == 0 && i + 1 < argc)
        {
            audioLatencyMs = atoi(argv[++i]);
            latencyFromFlag = true;
            if (audioLatencyMs < 5)
                audioLatencyMs = 5;
        }
        else if (strcmp(argv[i], "--input-script") == 0 && i + 1 < argc)
        {
            inputScript = argv[++i];
        }
        else if (strcmp(argv[i], "--audio-in") == 0 && i + 1 < argc)
        {
            audioIn = argv[++i];
        }
        else if (strcmp(argv[i], "--midi") == 0 && i + 1 < argc)
        {
            midiName = argv[++i];
        }
        else if (strcmp(argv[i], "--midi-port") == 0 && i + 1 < argc)
        {
            midiPort = argv[++i];
        }
        else if (strcmp(argv[i], "--midi-log") == 0 && i + 1 < argc)
        {
            midiLog = argv[++i];
        }
        else if (strcmp(argv[i], "--virtual-time") == 0)
        {
            virtualTime = true;
        }
        else if (strcmp(argv[i], "--headless") == 0)
        {
            videoName = "none";
        }
        else if (strcmp(argv[i], "--video") == 0 && i + 1 < argc)
        {
            videoName = argv[++i];
        }
        else if (strcmp(argv[i], "--audio") == 0 && i + 1 < argc)
        {
            audioName = argv[++i];
            audioFromFlag = true;
        }
        else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc)
        {
            scale = atoi(argv[++i]);
            if (scale < 1)
                scale = 1;
        }
        else if (strcmp(argv[i], "--draw") == 0 && i + 1 < argc &&
                 (strcmp(argv[i + 1], "lists") == 0 || strcmp(argv[i + 1], "screen") == 0))
        {
            drawLists = strcmp(argv[++i], "lists") == 0;
        }
        else if (strcmp(argv[i], "--redraw-all") == 0)
        {
            redrawAll = true;
        }
        else if (strcmp(argv[i], "--record-frames") == 0 && i + 1 < argc)
        {
            recordFrames = argv[++i];
        }
        else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc)
        {
            screenshot = argv[++i];
        }
        else if (strcmp(argv[i], "--project") == 0 && i + 1 < argc)
        {
            projectName = argv[++i];
        }
        else if (strcmp(argv[i], "--render") == 0 && i + 1 < argc)
        {
            const char* what = argv[++i];
            if (strcmp(what, "song") == 0)
                renderMode = exportSong;
            else if (strcmp(what, "stems") == 0)
                renderMode = exportSongStems;
            else
            {
                usage();
                return 2;
            }
        }
        else
        {
            yiphopLog("yiphop: unknown option or missing value: %s\n", argv[i]);
            usage();
            return 2;
        }
    }

    const HostWindowBackend* video = findHostBackend(hostWindowBackends, videoName);
    if (video == 0)
    {
        yiphopLog("yiphop: no video backend %s in this build: %s\n", videoName,
                backendList(hostWindowBackends).c_str());
        return 2;
    }
    const HostAudioBackend* sound = findHostBackend(hostAudioBackends, audioName);
    if (sound == 0)
    {
        yiphopLog("yiphop: no audio backend %s in this build: %s\n", audioName,
                backendList(hostAudioBackends).c_str());
        return 2;
    }

    // Create the data folder if needed, and write the built-in System files
    // when they are missing or older than this binary's.
    if (!hostSetUpDataFolder(dataDir))
        return 1;

    static HostPlatform platform;
    if (!platform.init(dataDir.c_str(), configPath, !dataDirGiven))
        return 1;
    if (midiLog != 0 && !platform.getHostMidi().openLog(midiLog))
    {
        fprintf(stderr, "yiphop: cannot write the MIDI log %s\n", midiLog);
        return 1;
    }
    // The log and crash reports for testers (Logs/ in the data folder).
    if (getenv("YIPHOP_LOG") == 0 || strcmp(getenv("YIPHOP_LOG"), "0") != 0)
        yiphopLogOpen(dataDir.c_str());
    {
        char about[1024];
        snprintf(about, sizeof(about),
                 "yiphop %d.%d.%d (%s)\nbuilt %s %s with %s, for %s (%s-endian, %d-bit pointers)\n",
                 PRODUCT_VER_1, PRODUCT_VER_2, PRODUCT_VER_3, yiphopGitInfo, yiphopBuildWhere,
                 yiphopBuildDate, compilerName().c_str(), targetName(),
                 YIPHOP_LITTLE_ENDIAN ? "little" : "big", (int)(sizeof(void*) * 8));
        yiphopLog("%s", about);
        struct utsname un;
        if (uname(&un) == 0)
            yiphopLog("system: %s %s %s %s (%s), %ld CPU(s)", un.sysname, un.release, un.version,
                      un.machine, un.nodename, hostCpuCount());
        std::string args;
        for (int i = 1; i < argc; i++)
        {
            args += ' ';
            args += argv[i];
        }
        yiphopLog("started: %s%s", argv[0], args.c_str());
        yiphopLog("data folder: %s", dataDir.c_str());
        yiphopLog("video: %s, audio: %s", video->name, sound->name);
        hostCrashInstall(about);
    }
    if (!HostMidiDevices::start(platform.getHostMidi(), platform.getHostConfigManager(), midiName,
                                midiPort))
        return 1;
    if (getenv("YIPHOP_CRASH_TEST") != 0)
    {
        yiphopLog("yiphop: YIPHOP_CRASH_TEST: crashing on purpose");
        volatile int* nowhere = 0;
        *nowhere = 1;
    }
    if (renderMode >= 0 || virtualTime)
        platform.getHostTimer().setVirtual(true);
    platform.getHostDisplay().setDrawLists(drawLists);
    display.setRedrawAll(redrawAll);
    if (getenv("YIPHOP_BENCH") != 0)
    {
        displayBench::enabled = true;
        displayBench::setClock(benchClock);
        benchRenderer = &platform.getHostDisplay().getRenderer();
        atexit(benchReport);
    }
    if (recordFrames != 0 && !platform.getHostDisplay().startRecording(recordFrames))
    {
        yiphopLog("yiphop: cannot write %s\n", recordFrames);
        return 1;
    }

    Tracker* tracker = Tracker::getInstance();

    void (*startDisplay)(Platform*) = tracker->getStartDisplayFunc();
    if (startDisplay != 0)
        startDisplay(&platform);

    // Until the config is read: the host keeps its latency, and the volume
    // stays off the system level (HostCodec).
    mtConfig.general.audioLatency = 255;
    mtConfig.general.volumeTarget = 255;
    tracker->init(&platform);

    if (stressProject != 0 || midiProject != 0 || testProject != 0)
    {
        // Let start-up settle (the file manager opens the workspace), then write.
        for (int ms = 0; ms < 3000 || newFileManager.getStatus() != fmIdle; ms++)
        {
            platform.update();
            tracker->update();
            platform.getHostTimer().advanceUs(1000);
            if (ms > 60000)
                break;
        }
        bool ok = true;
        if (stressProject != 0)
        {
            ok = newFileManager.writeStressProject(stressProject);
            fprintf(stderr, "%s\n", ok ? "stress project written" : "stress project failed (see the log)");
        }
        if (midiProject != 0)
        {
            bool written = newFileManager.writeMidiProject(midiProject);
            fprintf(stderr, "%s\n", written ? "MIDI project written" : "MIDI project failed (see the log)");
            ok = ok && written;
        }
        if (testProject != 0)
        {
            bool written = newFileManager.writeTestProject(testProject);
            fprintf(stderr, "%s\n", written ? "test project written" : "test project failed (see the log)");
            ok = ok && written;
        }
        return ok ? 0 : 1;
    }
    platform.getHostCodec().setFixedQuiet(fixedQuiet);

    if (renderMode >= 0)
        return render(platform, tracker, (uint8_t)renderMode, projectName);

    HostWindow* window = 0;
    if (video->create != 0)
    {
        window = video->create();
        int cols = Ft812Renderer::kWidth + (showPanel ? HostPanel::kExtraCols : 0);
        int rows = Ft812Renderer::kHeight + (showPanel ? HostPanel::kExtraRows : 0);
        if (!window->open("yiphop", cols, rows, scale))
            return 1;
        // Frames in the window's own pixel order, when it can show them so.
        // (YIPHOP_SWAP_RB, below, forces it without a window, for checks.)
        if (window->prefersSwappedFrames())
        {
            platform.getHostDisplay().getRenderer().setSwapRedBlue(true);
            window->setFrameSwapped(true);
            yiphopLog("video: frames drawn in the window's pixel order (red and blue swapped)");
        }
        // The renderer draws into the window's image where it can.
        static RendererFrameTarget frameTarget(platform.getHostDisplay().getRenderer());
        window->setFrameTarget(&frameTarget);
    }
    if (getenv("YIPHOP_SWAP_RB") != 0 && window == 0)
        platform.getHostDisplay().getRenderer().setSwapRedBlue(true);
    HostAudio* audio = 0;
    // Sound with a window, or without one when --audio names a backend (to
    // test the output and the audio thread headless).
    if ((window != 0 || audioFromFlag) && sound->create != 0)
    {
        audio = sound->create();
        if (audio != 0 && !audio->open(kSampleRate, audioLatencyMs))
        {
            yiphopLog("audio: %s could not be opened; no sound", sound->name);
            delete audio;
            audio = 0;
        }
        else if (audio != 0)
        {
            yiphopLog("audio: %s, %d Hz, latency %d ms", sound->name, (int)kSampleRate,
                      audioLatencyMs);
            platform.getHostCodec().attachOutput(audio);
        }
    }
    // Volume affects only where the output has a system level to choose.
    if (audio == 0 || !audio->hasSystemGain())
        configMenuHideVolumeTarget();

    static HostKeyMap keyMap;
    keyMap.load(keysPath != 0 ? std::string(keysPath) : dataDir + "/.config.kbd");
    HostPanel::setKeyMap(&keyMap);
    HostInput input(platform, showPanel, keyMap);
    HostPanel panel(platform);
    HostScript script(platform, input);
    if (inputScript != 0 && !script.load(inputScript))
        return 1;
    std::vector<std::string> screenshotFiles;
    bool scriptFailed = false; // a screenshot of the script's not written
    HostTestInput testInput;
    if (audioIn != 0 && !testInput.load(audioIn))
        return 1;
    uint32_t presentedFrame = (uint32_t)-1;
    bool quit = false;
    bool panelDrawn = false;

    // With sound, the audio thread renders as many blocks as the output has
    // room for (HostAudioThread.h), or the main loop does with virtual time
    // or YIPHOP_AUDIO_THREAD=0. Without sound the main loop renders blocks
    // at the sample rate's pace by the clock, and throws them away.
    platform.getHostMidi().startOutput();
    AudioOutput audioPass;
    audioPass.audio = audio;
    audioPass.testInput = audioIn != 0 ? &testInput : 0;
    audioPass.tracker = tracker;
    audioPass.platform = &platform;
    audioPass.latencyMs = audioLatencyMs;
    audioPass.latencyFromFlag = latencyFromFlag;
    audioPass.inputOpen = false;
    audioPass.inputWanted = false;
    audioPass.blocks = 0;
    audioPass.dry = 0;
    audioPass.skipDry = false;
    uint32_t blocksSeen = 0, drySeen = 0;
    uint32_t dryLogged = 0;
    uint64_t dryLoggedUs = 0;
    // YIPHOP_STALL_MS=N: every new frame takes N ms longer, while the audio
    // may run, as a slower machine's drawing would (for testing on a fast one).
    // The stall must stay inside the allowed section below.
    const char* stallEnv = getenv("YIPHOP_STALL_MS");
    useconds_t stallUs = stallEnv != 0 ? (useconds_t)atoi(stallEnv) * 1000 : 0;
    const char* threadEnv = getenv("YIPHOP_AUDIO_THREAD");
    bool audioThreaded = audio != 0 && !virtualTime &&
                         !(threadEnv != 0 && strcmp(threadEnv, "0") == 0) &&
                         HostAudioThread::start(runAudioPass, &audioPass);
    Timer* timer = platform.getTimer();
    uint64_t blocksDone = 0;
    uint32_t startMs = timer->millis();
    uint32_t volumePollMs = startMs;

    // YIPHOP_TIMING=1: print once a second where the loop's time goes.
    LoopTiming timing(getenv("YIPHOP_TIMING") != 0);

    // --project NAME: open Projects/NAME once the start-up file operations
    // have been idle for a second, as --render does.
    static char projectsPath[] = "/Projects";
    static char projectBuf[64];
    bool projectPending = projectName != 0;
    uint32_t projectIdleSince = startMs;
    if (projectPending)
        snprintf(projectBuf, sizeof projectBuf, "%s", projectName);

    while (!quit)
    {
        timing.mark(LoopTiming::kOther);
        if (window != 0)
        {
            HostInputEvent event;
            while (window->poll(event))
            {
                if (!input.handle(event))
                    quit = true;
                timing.events++;
            }
        }
        timing.mark(LoopTiming::kEvents);

        if (projectPending)
        {
            uint32_t now = timer->millis();
            if (newFileManager.getStatus() != fmIdle)
                projectIdleSince = now;
            else if (now - projectIdleSince >= 1000 && now - startMs >= kRenderStartDelayUs / 1000)
            {
                projectPending = false;
                if (!newFileManager.openProject(projectsPath, projectBuf))
                {
                    yiphopLog("yiphop: cannot open project \"%s\"\n", projectBuf);
                    HostAudioThread::stop();
                    platform.getHostMidi().stopOutput();
                    return 1;
                }
            }
        }
        if (inputScript != 0 && !script.update(timer->millis() - startMs))
            quit = true;
        script.takeScreenshots(screenshotFiles);
        for (size_t i = 0; i < screenshotFiles.size(); i++)
        {
            if (!saveScreenshot(platform.getHostDisplay(), window != 0 && showPanel ? &panel : 0,
                                screenshotFiles[i].c_str()))
                scriptFailed = true;
        }
        platform.update();
        tracker->update();
        timing.mark(LoopTiming::kTracker);

        // Follow the system output level when something else moves it.
        if (audio != 0 && audio->hasSystemGain() && timer->millis() - volumePollMs >= 250)
        {
            volumePollMs = timer->millis();
            uint8_t volume;
            if (platform.getHostCodec().systemVolumeChanged(volume))
                masterParamsVolumeFromHost(volume);
        }

        if (audio != 0)
        {
            // With the thread, the audio renders on its own (HostAudioThread).
            if (!audioThreaded)
                runAudioPass(&audioPass);
            uint32_t blocks = audioPass.blocks;
            timing.blocks += blocks - blocksSeen;
            blocksSeen = blocks;
            uint32_t dry = audioPass.dry;
            timing.dry += dry - drySeen;
            drySeen = dry;
            // Dropouts go in the log, at most one line a second.
            if (dry != dryLogged && LoopTiming::nowUs() - dryLoggedUs >= 1000000)
            {
                yiphopLog("dropouts: %u (total %u, audio latency %d ms)", dry - dryLogged, dry,
                          audioPass.latencyMs);
                dryLogged = dry;
                dryLoggedUs = LoopTiming::nowUs();
            }
        }
        else
        {
            uint64_t blocksDue =
              (uint64_t)(timer->millis() - startMs) * kSampleRate / 1000 / AUDIO_BLOCK_SAMPLES;
            static int16_t left[AUDIO_BLOCK_SAMPLES];
            static int16_t right[AUDIO_BLOCK_SAMPLES];
            // Heard by nobody, but MIDI keeps their time: a latency covers
            // a slow pass of this loop, as a sound output's would.
            uint32_t latencyUs = virtualTime ? 0 : 40000;
            followInput(audioPass);
            while (blocksDone < blocksDue)
            {
                beginMidiBlock(platform,
                               (uint64_t)startMs * 1000 + latencyUs +
                                 blocksDone * AUDIO_BLOCK_SAMPLES * 1000000 / kSampleRate,
                               latencyUs);
                feedInput(audioPass);
                tracker->updateAudioBuffers(left, right, AUDIO_BLOCK_SAMPLES);
                platform.getHostMidi().endBlock();
                blocksDone++;
                timing.blocks++;
            }
        }
        timing.mark(LoopTiming::kAudio);

        if (maxSeconds >= 0 && (long)(timer->millis() - startMs) >= maxSeconds * 1000)
            break;

        // From here to the end of the pass the main loop touches only pixels
        // and the window: the audio thread may run meanwhile.
        {
            AudioAllowed allowed;

            // YIPHOP_BENCH without a window still renders each new frame, as a
            // window would show it: the list path's drawing happens there.
            if (window != 0 || displayBench::enabled)
            {
                HostDisplayDriver& display = platform.getHostDisplay();
                if (display.getFrameCount() != presentedFrame || (showPanel && panel.changed()))
                {
                    // Re-render the screen only for a new frame; a panel change
                    // alone leaves the screen's pixels as they are.
                    const uint32_t* pixels = display.getRenderer().pixels();
                    // The parts of the window that changed: the screen's boxes,
                    // then the panel's.
                    static const int kScreenBoxes = 8;
                    static const int kMaxBoxes = kScreenBoxes + HostPanel::kMaxBoxes;
                    ScreenRect boxes[kMaxBoxes];
                    int boxCount = 0;
                    if (display.getFrameCount() != presentedFrame)
                    {
                        displayBench::Timed timed(displayBench::kRender);
                        benchFrames++;
                        pixels = display.renderFrame();
                        if (stallUs != 0)
                            usleep(stallUs);
                        boxCount = display.takeChanged(boxes, kScreenBoxes);
                    }
                    presentedFrame = display.getFrameCount();
                    timing.mark(LoopTiming::kRender);
                    // The screen's render never touches the panel's pixels, so the
                    // panel is redrawn only when what it shows changes.
                    if (window != 0 && showPanel && (!panelDrawn || panel.changed()))
                    {
                        if (panel.draw(display.getRenderer()))
                        {
                            for (int b = 0; b < panel.drawnCount; b++)
                            {
                                const HostPanel::Box& d = panel.drawnBoxes[b];
                                ScreenRect box = { (int16_t)d.x0, (int16_t)d.y0, (int16_t)d.x1, (int16_t)d.y1 };
                                boxes[boxCount++] = box;
                            }
                        }
                        panelDrawn = true;
                    }
                    timing.mark(LoopTiming::kPanel);
                    {
                        displayBench::Timed timed(displayBench::kPresent);
                        HostRect rects[kMaxBoxes];
                        int rectCount = 0;
                        for (int b = 0; b < boxCount; b++)
                        {
                            const ScreenRect& r = boxes[b];
                            if (r.x1 > r.x0 && r.y1 > r.y0)
                            {
                                HostRect h = { r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0 };
                                rects[rectCount++] = h;
                            }
                        }
                        // One present for the frame: a window may wait for each.
                        if (window != 0 && rectCount > 0)
                            window->presentRects(pixels, display.getRenderer().frameWidth(), rects,
                                                 rectCount);
                    }
                    timing.mark(LoopTiming::kPresent);
                    timing.frames++;
                }
            }

            timing.mark(LoopTiming::kOther);
            if (virtualTime)
                platform.getHostTimer().advanceUs(1000);
            else
                usleep(1000);
        }
        timing.mark(LoopTiming::kSleep);
        timing.report();
    }
    HostAudioThread::stop();
    HostMidiDevices::stop();
    platform.getHostCodec().attachOutput(0);
    delete audio;
    // The screenshot shows the screen at quit, before saving can change it.
    if (screenshot != 0)
    {
        HostDisplayDriver& display = platform.getHostDisplay();
        if (!saveScreenshot(display, window != 0 && showPanel ? &panel : 0, screenshot))
            return 1;
        if (display.getRenderer().unknownWords() != 0)
            yiphopLog("yiphop: %u display list words not understood\n",
                    display.getRenderer().unknownWords());
    }
    if (audio != 0)
        yiphopLog("quit: %u audio blocks, %u dropouts", (unsigned)audioPass.blocks,
                  (unsigned)audioPass.dry);
    saveOnQuit(platform, tracker, virtualTime);
    platform.getHostDisplay().finishRecording();

    platform.getHostPads().releaseAll();
    platform.getHostButtons().releaseAll();

    printf("yiphop: %u frames, %llu audio blocks\n",
           platform.getHostDisplay().getFrameCount(),
           (unsigned long long)blocksDone);
    if (window != 0)
        window->setFrameTarget(0);
    delete window;
    return scriptFailed ? 1 : 0;
}
