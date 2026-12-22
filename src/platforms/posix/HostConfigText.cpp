#include "HostConfigText.h"
#include "yiphopLog.h"
#include "mtStructs.h"
#include "mtConfig.h"

#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
// Settings of yiphop's own, not in the Tracker's struct, start with one of
// these (read with configTextString).
const char* const kHostPrefixes[] = { "folders.", "midiHost." };

bool hostSetting(const std::string& name)
{
    for (size_t i = 0; i < sizeof(kHostPrefixes) / sizeof(kHostPrefixes[0]); i++)
    {
        if (name.compare(0, strlen(kHostPrefixes[i]), kHostPrefixes[i]) == 0)
            return true;
    }
    return false;
}

enum FieldType
{
    kU8,
    kU16,
    kI16,
    kF32
};

struct Field
{
    const char* name;
    uint32_t offset; // in the image (the struct is at address 0)
    FieldType type;
    uint32_t count;
    const char* comment; // written above the line
};

uint32_t typeSize(FieldType t)
{
    return t == kU8 ? 1 : (t == kF32 ? 4 : 2);
}

uint32_t offsetIn(const void* member)
{
    return (uint32_t)((const uint8_t*)member - (const uint8_t*)&mtConfig);
}

// Every field of strMtConfig but the header's id and size and the sections'
// size fields (they follow from the struct) and general.savedPadding. A
// field added to the struct goes here too.
#define FIELD(m, t, c)                                                                     \
    { #m, offsetIn(&mtConfig.m), t, (uint32_t)(sizeof(mtConfig.m) / typeSize(t)), c }

const Field* fields(int& count)
{
    static const Field table[] = {
        FIELD(header.version, kU8,
              "Version of the settings layout. Set by yiphop; do not edit."),

        FIELD(audioCodecConfig.inSelect, kU8,
              "Recording source: 0 = line in, 1 = microphone (the Tracker's inputs)."),
        FIELD(audioCodecConfig.outSelect, kU8,
              "Audio output on the Tracker: 0 = line out, 1 = headphones."),
        FIELD(audioCodecConfig.headphoneVolume, kF32,
              "Headphone volume of an older firmware (raw float bits). Unused; kept for the Tracker."),
        FIELD(audioCodecConfig.inputGain, kU8,
              "Microphone gain on the Tracker, 0-63."),
        FIELD(audioCodecConfig.mutedHeadphone, kU8,
              "Headphones muted: 0 = no, 1 = yes. Tracker hardware."),
        FIELD(audioCodecConfig.mutedLineOut, kU8,
              "Line out muted: 0 = no, 1 = yes. Tracker hardware."),
        FIELD(audioCodecConfig.lineInLeft, kU8,
              "Line in sensitivity, left, 0-15 (Master > Line in). Tracker hardware."),
        FIELD(audioCodecConfig.lineInRight, kU8,
              "Line in sensitivity, right, 0-15. Tracker hardware."),
        FIELD(audioCodecConfig.lineOutLeft, kU8,
              "Line out level, left, 13-31. Tracker hardware."),
        FIELD(audioCodecConfig.lineOutRight, kU8,
              "Line out level, right, 13-31. Tracker hardware."),
        FIELD(audioCodecConfig.volume, kU8,
              "Master volume, 0-100 (Master > Volume). System > Volume affects says what it controls."),

        FIELD(firmware.ver_1, kU8,
              "Version of yiphop that last saved these settings (major). Set by yiphop."),
        FIELD(firmware.ver_2, kU8,
              "Version of yiphop that last saved these settings (minor). Set by yiphop."),
        FIELD(firmware.ver_3, kU8,
              "Version of yiphop that last saved these settings (patch). Set by yiphop."),
        FIELD(firmware.beta, kU8,
              "Beta number of that version (255 = release). Set by yiphop."),
        FIELD(firmware.eepromStructVer, kU8,
              "Version of the settings layout. Set by yiphop; do not edit."),

        FIELD(midi.clkIn, kU8,
              "MIDI > Clock in: 0 = internal, 1 = follow MIDI clock in."),
        FIELD(midi.clkOut, kU8,
              "MIDI > Clock out: 0 = off, 1 = send MIDI clock."),
        FIELD(midi.transportIn, kU8,
              "MIDI > Transport in: 0 = internal, 1 = follow MIDI start/stop."),
        FIELD(midi.transportOut, kU8,
              "MIDI > Transport out: 0 = off, 1 = send MIDI start/stop."),
        FIELD(midi.notesInMode, kU8,
              "MIDI > Notes in: 0 = off, 1 = play notes from MIDI in."),
        FIELD(midi.notesInChannel, kU8,
              "MIDI > Notes in channel: 0 = all, 1-16 = that channel."),
        FIELD(midi.notesOutMode, kU8,
              "MIDI > MIDI out: 0 = off, 1 = send notes to MIDI out."),
        FIELD(midi.ccInMode, kU8,
              "MIDI > CC in: 0 = off, 1 = take control changes from MIDI in."),
        FIELD(midi.ccInChannel, kU8,
              "MIDI > CC in channel: 0 = all, 1-16 = that channel."),
        FIELD(midi.middleC, kU8,
              "MIDI > Middle C: 0 = C-3, 1 = C-4, 2 = C-5, 3 = C-6."),
        FIELD(midi.slaveClockComp, kU8,
              "MIDI > Clock sync correction: 0-12 for -6 to +6."),
        FIELD(midi.programChangeInMode, kU8,
              "MIDI > Program Change in: 0 = off, 1 = take program changes from MIDI in."),
        FIELD(midi.programChangeInChannel, kU8,
              "MIDI > Program Change in channel: 0 = all, 1-16 = that channel."),

        FIELD(values.padsLightBack, kU8,
              "Pad light level for pads in use, 0-31 (follows General > Pads brightness)."),
        FIELD(values.padsLightFront, kU8,
              "Pad light level for a pressed pad, 0-31 (follows General > Pads brightness)."),
        FIELD(values.padsLightBackDim, kU8,
              "Dimmed pad light level, 0-31 (follows General > Pads brightness)."),
        FIELD(values.perfTracksPatterns, kU16,
              "Performance mode: the pattern each track plays, one value per track (1-255)."),
        FIELD(values.perfFxPlaces, kU8,
              "Performance mode: which effect sits in each of the 12 effect rows."),
        FIELD(values.perfFxValues, kI16,
              "Performance mode: the 4 stored values of each of the 12 effect rows (-1 = none)."),
        FIELD(values.perfSelectedValues, kU8,
              "Performance mode: which of the 4 stored values each effect row uses (0-3)."),
        FIELD(values.perfTracksState, kU8,
              "Performance mode: state of each track, one value per track."),

        FIELD(general.radioRegion, kU8,
              "Radio region of an older Tracker. Unused."),
        FIELD(general.dispBrightness, kU8,
              "General > Display brightness: 0 = low, 1 = medium, 2 = high. Tracker hardware."),
        FIELD(general.padsBrightness, kU8,
              "General > Pads brightness: 0 = low, 1 = medium, 2 = high."),
        FIELD(general.mtpState, kU8,
              "USB file transfer (MTP) on the Tracker. Unused in yiphop."),
        FIELD(general.recOptions, kU8,
              "General > Recording options: 0 = only notes, 1 = microtiming, 2 = velocity, 3 = microtiming + velocity."),
        FIELD(general.performanceSource, kU8,
              "Project Settings > Performance presets: 0 = global, 1 = per project."),
        FIELD(general.numberingMode, kU8,
              "General > Numbering mode: 0 = decimal from 0, 1 = decimal from 1, 2 = hexadecimal."),
        FIELD(general.padPreviewInPatternEdit, kU8,
              "General > Pads preview in the pattern editor: 0 = off, 1 = track, 2 = pattern."),
        FIELD(general.patternArrangement, kU8,
              "General > Pattern arrangement: 0 = vertical revolver, 1 = vertical original, 2 = horizontal."),
        FIELD(general.patternInfo, kU8,
              "General > Pattern top info: 0 = additional info, 1 = track names, 2 = off."),
        FIELD(general.lineInOutType, kU8,
              "Line in/out type of an older Tracker. Unused."),
        FIELD(general.theme, kU8,
              "General > Display theme: 0 = original, 1 = monochrome, 2 = anniversary."),
        FIELD(general.font, kU8,
              "General > Display font: 0 = original (the only one)."),
        FIELD(general.previewVolume, kU8,
              "Volume of sample previews, 0-100."),
        FIELD(general.recThreshold, kU8,
              "General > Recording threshold: 0-15 for 0 to -60 dB in steps of 4."),
        FIELD(general.noteDisplayMode, kU8,
              "General > Note display: 0 = original, 1 = traditional."),
        FIELD(general.confirmFileDelete, kU8,
              "General > File Manager: 0 = confirm all, 1 = confirm delete, 2 = never ask."),
        FIELD(general.audioLatency, kU8,
              "System > Audio latency (yiphop): 0-7 for 10, 20, 30, 40, 60, 80, 120, 200 ms."),
        FIELD(general.volumeTarget, kU8,
              "System > Volume affects (yiphop): 0 = the system's volume, 1 = yiphop's own."),

        FIELD(interface.fxPopupDescription, kU8,
              "Show descriptions in the effect list popup: 0 = no, 1 = yes."),
        FIELD(interface.functionKeysBinding, kU8,
              "Screen each of the 8 function keys opens (an index into the mode list)."),

        FIELD(metronome.state, kU8,
              "Metronome > State: 0 = off, 1 = on."),
        FIELD(metronome.preRoll, kU8,
              "Metronome > Pre roll before recording: 0 = off, 1 = on."),
        FIELD(metronome.timeSignatureNumerator, kU8,
              "Metronome > Time signature num: 0-11 for 1-12."),
        FIELD(metronome.timeSignatureDenominator, kU8,
              "Metronome > Time signature denum: 0-11 for 1-12."),
        FIELD(metronome.volume, kU8,
              "Metronome > Volume, 0-100."),

        FIELD(debug.debugLogState, kU8,
              "Debug log on the Tracker. Unused in yiphop."),

        FIELD(common.equalSliceNumber, kU8,
              "Sample editor: number of equal slices, up to 48."),
        FIELD(common.usbAudioMode, kU8,
              "USB audio mode on the Tracker (0-3). Unused in yiphop."),
        FIELD(common.usbSpeedMode, kU8,
              "USB speed on the Tracker (0-1). Unused in yiphop."),
    };
    count = (int)(sizeof(table) / sizeof(table[0]));
    return table;
}

#undef FIELD

void appendValue(std::string& out, const uint8_t* p, FieldType t)
{
    char buf[32];
    switch (t)
    {
        case kU8:
            snprintf(buf, sizeof(buf), "%u", (unsigned)*p);
            break;
        case kU16:
        {
            uint16_t v;
            memcpy(&v, p, 2);
            snprintf(buf, sizeof(buf), "%u", (unsigned)v);
            break;
        }
        case kI16:
        {
            int16_t v;
            memcpy(&v, p, 2);
            snprintf(buf, sizeof(buf), "%d", (int)v);
            break;
        }
        default:
        {
            // %.9g reads back exactly; a NaN or infinity (such as an
            // erased 0xFFFFFFFF) is written as its bits.
            float v;
            uint32_t bits;
            memcpy(&v, p, 4);
            memcpy(&bits, p, 4);
            if (v == v && v - v == 0.0f)
                snprintf(buf, sizeof(buf), "%.9g", (double)v);
            else
                snprintf(buf, sizeof(buf), "0x%08x", (unsigned)bits);
            break;
        }
    }
    out += buf;
}

// Parses count values of type t from s into out (host byte order).
bool parseValues(const char* s, FieldType t, uint32_t count, uint8_t* out)
{
    for (uint32_t i = 0; i < count; i++)
    {
        char* end;
        uint8_t* p = out + i * typeSize(t);
        while (*s == ' ' || *s == '\t')
            s++;
        if (t == kF32 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        {
            unsigned long bits = strtoul(s + 2, &end, 16);
            if (end == s + 2 || bits > 0xFFFFFFFFul)
                return false;
            uint32_t b = (uint32_t)bits;
            memcpy(p, &b, 4);
        }
        else if (t == kF32)
        {
            double d = strtod(s, &end);
            if (end == s)
                return false;
            float v = (float)d;
            memcpy(p, &v, 4);
        }
        else
        {
            long v = strtol(s, &end, 10);
            if (end == s)
                return false;
            if (t == kU8)
            {
                if (v < 0 || v > 255)
                    return false;
                *p = (uint8_t)v;
            }
            else if (t == kU16)
            {
                if (v < 0 || v > 65535)
                    return false;
                uint16_t u = (uint16_t)v;
                memcpy(p, &u, 2);
            }
            else
            {
                if (v < -32768 || v > 32767)
                    return false;
                int16_t u = (int16_t)v;
                memcpy(p, &u, 2);
            }
        }
        s = end;
    }
    while (*s == ' ' || *s == '\t' || *s == '\r')
        s++;
    return *s == 0;
}

std::string trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r");
    if (a == std::string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r");
    return s.substr(a, b - a + 1);
}

// name -> value text, for every "name = value" line; other non-comment
// lines are counted in bad.
std::map<std::string, std::string> parseLines(const char* text, int& bad)
{
    std::map<std::string, std::string> lines;
    bad = 0;
    const char* p = text;
    while (*p != 0)
    {
        const char* e = strchr(p, '\n');
        std::string line = e != 0 ? std::string(p, e - p) : std::string(p);
        p = e != 0 ? e + 1 : p + line.size();
        line = trim(line);
        if (line.empty() || line[0] == '#')
            continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos)
        {
            yiphopLog("config text: not a setting: %s", line.c_str());
            bad++;
            continue;
        }
        lines[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    return lines;
}
} // namespace

void configDefaultImage(uint8_t* image, uint32_t size)
{
    // resetConfig() writes the defaults into mtConfig itself: keep what is
    // there and put it back afterwards.
    strMtConfig saved;
    memcpy(&saved, &mtConfig, sizeof(mtConfig));
    resetConfig();
    // The sizes forceSaveConfig() writes, so readConfig() reads every part.
    mtConfig.audioCodecConfig.size = sizeof(mtConfig.audioCodecConfig);
    mtConfig.firmware.size = sizeof(mtConfig.firmware);
    mtConfig.midi.size = sizeof(mtConfig.midi);
    mtConfig.values.size = sizeof(mtConfig.values);
    mtConfig.general.size = sizeof(mtConfig.general);
    mtConfig.interface.size = sizeof(mtConfig.interface);
    mtConfig.metronome.size = sizeof(mtConfig.metronome);
    mtConfig.debug.size = sizeof(mtConfig.debug);
    mtConfig.common.size = sizeof(mtConfig.common);
    memset(image, 0xFF, size);
    memcpy(image, &mtConfig, sizeof(mtConfig) < size ? sizeof(mtConfig) : size);
    memcpy(&mtConfig, &saved, sizeof(mtConfig));
}

std::string configTextString(const char* text, const char* name, const std::string& fallback)
{
    int bad;
    std::map<std::string, std::string> lines = parseLines(text, bad);
    std::map<std::string, std::string>::const_iterator it = lines.find(name);
    return it != lines.end() ? it->second : fallback;
}

std::string configTextFormat(const uint8_t* image)
{
    int count;
    const Field* f = fields(count);
    std::string out = "# yiphop settings: one setting per line, name = value(s).\n"
                      "# Unknown names are ignored; a missing setting keeps its default.\n";
    for (int i = 0; i < count; i++)
    {
        out += "\n# ";
        out += f[i].comment;
        out += '\n';
        out += f[i].name;
        out += " =";
        for (uint32_t k = 0; k < f[i].count; k++)
        {
            out += ' ';
            appendValue(out, image + f[i].offset + k * typeSize(f[i].type), f[i].type);
        }
        out += '\n';
    }
    return out;
}

void configTextApply(const char* text, uint8_t* image, int* badOut)
{
    int bad;
    std::map<std::string, std::string> lines = parseLines(text, bad);
    int count;
    const Field* f = fields(count);
    uint8_t value[256];
    for (std::map<std::string, std::string>::const_iterator it = lines.begin(); it != lines.end(); ++it)
    {
        if (hostSetting(it->first))
            continue; // yiphop's own settings (configTextString)
        int i = 0;
        while (i < count && it->first != f[i].name)
            i++;
        if (i == count || f[i].count * typeSize(f[i].type) > sizeof(value) ||
            !parseValues(it->second.c_str(), f[i].type, f[i].count, value))
        {
            bad++;
            continue;
        }
        memcpy(image + f[i].offset, value, f[i].count * typeSize(f[i].type));
    }
    if (badOut != 0)
        *badOut = bad;
}

int configTextCompare(const uint8_t* image, const char* text)
{
    int differences;
    std::map<std::string, std::string> lines = parseLines(text, differences);
    int count;
    const Field* f = fields(count);
    uint8_t value[256];
    for (int i = 0; i < count; i++)
    {
        uint32_t bytes = f[i].count * typeSize(f[i].type);
        std::map<std::string, std::string>::iterator it = lines.find(f[i].name);
        if (it == lines.end())
        {
            yiphopLog("config text: %s missing", f[i].name);
            differences++;
            continue;
        }
        if (!parseValues(it->second.c_str(), f[i].type, f[i].count, value))
        {
            yiphopLog("config text: %s: cannot read \"%s\"", f[i].name, it->second.c_str());
            differences++;
        }
        else if (memcmp(value, image + f[i].offset, bytes) != 0)
        {
            std::string binary;
            for (uint32_t k = 0; k < f[i].count; k++)
            {
                if (k > 0)
                    binary += ' ';
                appendValue(binary, image + f[i].offset + k * typeSize(f[i].type), f[i].type);
            }
            yiphopLog("config text: %s is %s, the binary says %s", f[i].name, it->second.c_str(),
                      binary.c_str());
            differences++;
        }
        lines.erase(it);
    }
    for (std::map<std::string, std::string>::const_iterator it = lines.begin(); it != lines.end(); ++it)
    {
        yiphopLog("config text: unknown setting %s", it->first.c_str());
        differences++;
    }
    return differences;
}
