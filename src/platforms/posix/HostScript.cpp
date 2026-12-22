#include "yiphopLog.h"
#include "HostScript.h"

#include "HostPlatform.h"
#include "HostInput.h"
#include "HostKeyMap.h"

#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void onPotChange(uint8_t n, int16_t value);

namespace
{
struct ByTime
{
    template <class A>
    bool operator()(const A& a, const A& b) const
    {
        return a.ms < b.ms;
    }
};
} // namespace

HostScript::HostScript(HostPlatform& platform_, HostInput& input_)
    : platform(platform_),
      input(input_),
      next(0)
{
}

bool HostScript::load(const char* path)
{
    FILE* f = fopen(path, "r");
    if (f == NULL)
    {
        yiphopLog("yiphop: cannot read %s\n", path);
        return false;
    }
    char line[256];
    int lineNo = 0;
    bool ok = true;
    unsigned long lastMs = 0;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        lineNo++;
        char* hash = strchr(line, '#');
        if (hash != NULL)
            *hash = 0;
        unsigned long ms;
        char verb[32], what[32];
        int value = 0;
        const char* start = line + strspn(line, " \t");
        bool relative = *start == '+';
        int n = sscanf(relative ? start + 1 : start, "%lu %31s %31s %d", &ms, verb, what, &value);
        if (n <= 0)
            continue; // blank
        if (relative)
            ms += lastMs;
        lastMs = ms;
        Action a;
        a.ms = (uint32_t)ms;
        a.pad = false;
        a.value = 0;
        a.modifiers = 0;
        if (n >= 2 && strcmp(verb, "quit") == 0)
        {
            a.kind = kQuit;
            actions.push_back(a);
            continue;
        }
        char file[256];
        if (n >= 3 && strcmp(verb, "screenshot") == 0 && sscanf(start, "%*s %*s %255s", file) == 1)
        {
            a.kind = kScreenshot;
            a.file = files.size();
            files.push_back(file);
            actions.push_back(a);
            continue;
        }
        if (n >= 2 && strcmp(verb, "midi") == 0)
        {
            // The hex bytes after "midi".
            const char* p = strstr(line, "midi") + 4;
            a.kind = kMidi;
            a.midiFirst = midiBytes.size();
            bool good = true;
            for (;;)
            {
                while (*p == ' ' || *p == '\t')
                    p++;
                if (*p == 0 || *p == '\n' || *p == '\r')
                    break;
                char* end;
                unsigned long byte = strtoul(p, &end, 16);
                if (end == p || byte > 0xFF || (*end != 0 && *end != ' ' && *end != '\t' && *end != '\n' && *end != '\r'))
                {
                    good = false;
                    break;
                }
                midiBytes.push_back((uint8_t)byte);
                a.value++;
                p = end;
            }
            if (!good || a.value == 0)
            {
                yiphopLog("yiphop: %s:%d: midi needs hex bytes, such as: midi 90 3c 64\n", path, lineNo);
                ok = false;
                midiBytes.resize(a.midiFirst);
                continue;
            }
            actions.push_back(a);
            continue;
        }
        if (n >= 3 && strcmp(verb, "key") == 0)
        {
            if (!HostKeyMap::parseKey(what, a.value, a.modifiers))
            {
                yiphopLog("yiphop: %s:%d: not a key: %s\n", path, lineNo, what);
                ok = false;
                continue;
            }
            a.kind = kKeyDown;
            actions.push_back(a);
            a.kind = kKeyUp;
            a.ms += 100;
            actions.push_back(a);
            continue;
        }
        if (n >= 3 && strcmp(verb, "encoder") == 0)
        {
            a.kind = kEncoder;
            a.value = atoi(what);
            actions.push_back(a);
            continue;
        }
        if (n == 4 && (strcmp(what, "button") == 0 || strcmp(what, "pad") == 0))
        {
            a.pad = strcmp(what, "pad") == 0;
            a.value = value;
            if (strcmp(verb, "press") == 0 || strcmp(verb, "tap") == 0)
            {
                a.kind = kPress;
                actions.push_back(a);
            }
            if (strcmp(verb, "release") == 0 || strcmp(verb, "tap") == 0)
            {
                a.kind = kRelease;
                if (strcmp(verb, "tap") == 0)
                    a.ms += 100;
                actions.push_back(a);
            }
            if (strcmp(verb, "press") == 0 || strcmp(verb, "release") == 0 || strcmp(verb, "tap") == 0)
                continue;
        }
        yiphopLog("yiphop: %s:%d: cannot read this action\n", path, lineNo);
        ok = false;
    }
    fclose(f);
    std::stable_sort(actions.begin(), actions.end(), ByTime());
    return ok;
}

bool HostScript::update(uint32_t elapsedMs)
{
    while (next < actions.size() && actions[next].ms <= elapsedMs)
    {
        const Action& a = actions[next++];
        HostSwitchGroup& group = a.pad ? platform.getHostPads() : platform.getHostButtons();
        switch (a.kind)
        {
            case kPress:
                group.press(a.value, platform.getTimer()->millis());
                break;
            case kRelease:
                group.release(a.value);
                break;
            case kEncoder:
                onPotChange(0, (int16_t)a.value);
                break;
            case kKeyDown:
            case kKeyUp:
            {
                // The modifiers go down first and up last, as typed.
                bool down = a.kind == kKeyDown;
                if (down && (a.modifiers & HostKeyMap::kAlt))
                    sendKey(HostInputEvent::kKeyAlt, true);
                if (down && (a.modifiers & HostKeyMap::kCtrl))
                    sendKey(HostInputEvent::kKeyControl, true);
                sendKey(a.value, down);
                if (!down && (a.modifiers & HostKeyMap::kCtrl))
                    sendKey(HostInputEvent::kKeyControl, false);
                if (!down && (a.modifiers & HostKeyMap::kAlt))
                    sendKey(HostInputEvent::kKeyAlt, false);
                break;
            }
            case kMidi:
                platform.getHostMidi().inject(&midiBytes[a.midiFirst], (size_t)a.value);
                break;
            case kScreenshot:
                screenshotsDue.push_back(files[a.file]);
                break;
            case kQuit:
                return false;
        }
    }
    return true;
}

void HostScript::takeScreenshots(std::vector<std::string>& out)
{
    out.clear();
    out.swap(screenshotsDue);
}

void HostScript::sendKey(int key, bool down)
{
    HostInputEvent e;
    memset(&e, 0, sizeof(e));
    e.type = down ? HostInputEvent::kKeyPress : HostInputEvent::kKeyRelease;
    e.key = key;
    input.handle(e);
}
