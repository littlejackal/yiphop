#include "HostMidiDevices.h"
#include "HostBackends.h"
#include "HostMidi.h"
#include "HostPlatform.h"
#include "yiphopLog.h"
#include "yiphopMidi.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <string>
#include <vector>

namespace
{
const int kMaxDevices = 8;
const int kMaxPorts = 32;
const int kTextSize = 32;

HostUartMidi* uart = 0;
HostConfigManager* settings = 0;
HostMidiBackend* backend = 0; // open, or 0

// The menu's rows. The texts are in place, so a list being drawn never
// points at freed memory.
const HostMidiBackendEntry* deviceRows[kMaxDevices];
const char* deviceTexts[kMaxDevices] = { "Off" };
char portBuffers[kMaxPorts][kTextSize] = { "-" };
const char* portTexts[kMaxPorts] = { portBuffers[0] };
std::string portNames[kMaxPorts]; // what each row opens: "" the default
YiphopMidiMenu menu = { 0, 0, 1, 1, deviceTexts, portTexts };

std::string wantedPort; // of the device chosen, as --midi-port takes it

const char* deviceText(const char* name)
{
    if (strcmp(name, "none") == 0)
        return "Off";
    if (strcmp(name, "coremidi") == 0)
        return "CoreMIDI";
    if (strcmp(name, "libmd") == 0)
        return "IRIX MIDI";
    if (strcmp(name, "net") == 0)
        return "Network";
    if (strcmp(name, "loopback") == 0)
        return "Loopback";
    return name;
}

const HostMidiBackendEntry* chosen()
{
    return deviceRows[menu.device];
}

bool isOff(const HostMidiBackendEntry* entry)
{
    return entry == 0 || entry->create == 0;
}

// The fonts have ASCII only.
void addPort(const char* text, const std::string& name)
{
    if (menu.portCount >= kMaxPorts)
        return;
    int row = menu.portCount++;
    int n = 0;
    for (; text[n] != 0 && n < kTextSize - 1; n++)
        portBuffers[row][n] = text[n] >= ' ' && (unsigned char)text[n] < 127 ? text[n] : '?';
    portBuffers[row][n] = 0;
    portTexts[row] = portBuffers[row];
    portNames[row] = name;
}

void fillPorts()
{
    menu.port = 0;
    menu.portCount = 0;
    const HostMidiBackendEntry* entry = chosen();
    if (isOff(entry))
    {
        addPort("-", "");
        return;
    }
    // Its ports are numbers and addresses, set in the settings file.
    bool byName = strcmp(entry->name, "net") != 0 && strcmp(entry->name, "loopback") != 0;
    if (byName)
        addPort(strcmp(entry->name, "coremidi") == 0 ? "Other apps" : "Default", "");
    if (backend == 0)
    {
        // Choosing this row tries again.
        menu.port = menu.portCount;
        addPort("Not available", wantedPort);
        return;
    }
    if (!byName)
    {
        addPort(strcmp(entry->name, "net") == 0 ? "Settings file" : "-", wantedPort);
        return;
    }
    std::vector<std::string> names;
    backend->ports(names);
    for (size_t i = 0; i < names.size(); i++)
        addPort(names[i].c_str(), names[i]);
    if (wantedPort.empty())
        return;
    int row = 0;
    for (int i = 1; i < menu.portCount && row == 0; i++)
    {
        if (portNames[i] == wantedPort)
            row = i;
    }
    for (int i = 1; i < menu.portCount && row == 0; i++)
    {
        if (hostMidiNameContains(portNames[i].c_str(), wantedPort.c_str()))
            row = i;
    }
    if (row == 0)
    {
        // Open, but without the port asked for (CoreMIDI).
        if (menu.portCount == kMaxPorts)
            menu.portCount--;
        row = menu.portCount;
        addPort(wantedPort.c_str(), wantedPort);
    }
    menu.port = (uint8_t)row;
}

void closeDevice()
{
    if (uart == 0)
        return;
    uart->stopOutput();
    uart->setBackend(0);
    if (backend != 0)
    {
        backend->close();
        delete backend;
        backend = 0;
    }
}

bool openDevice()
{
    const HostMidiBackendEntry* entry = chosen();
    if (!isOff(entry))
        backend = entry->create(wantedPort.empty() ? 0 : wantedPort.c_str());
    uart->setBackend(backend);
    fillPorts();
    return isOff(entry) || backend != 0;
}

// While running: the output thread comes back with the new backend.
void reopen()
{
    closeDevice();
    if (!openDevice())
        yiphopLog("yiphop: MIDI: %s could not be opened; going on without MIDI\n",
                  deviceTexts[menu.device]);
    else
        yiphopLog("yiphop: MIDI: now %s\n", deviceTexts[menu.device]);
    uart->startOutput();
}
} // namespace

bool hostMidiNameContains(const char* name, const char* part)
{
    size_t n = strlen(part);
    if (n == 0)
        return false;
    for (; *name != 0; name++)
    {
        if (strncasecmp(name, part, n) == 0)
            return true;
    }
    return false;
}

bool HostMidiDevices::start(HostUartMidi& midi, HostConfigManager& config, const char* name,
                            const char* port)
{
    uart = &midi;
    settings = &config;
    bool fromFlag = name != 0;
    if (name == 0)
        name = config.midiBackend().c_str();
    const HostMidiBackendEntry* wanted = findHostBackend(hostMidiBackends, name);
    if (wanted == 0)
    {
        std::string have;
        for (const HostMidiBackendEntry* e = hostMidiBackends; e->name != 0; e++)
            have += (have.empty() ? "" : ", ") + std::string(e->name);
        yiphopLog("yiphop: no MIDI backend \"%s\" in this build (have: %s)\n", name, have.c_str());
        if (fromFlag)
            return false;
        wanted = &hostMidiBackends[0];
    }

    // The loopback is for tests: only a row when it is in use.
    menu.device = 0;
    menu.deviceCount = 0;
    for (const HostMidiBackendEntry* e = hostMidiBackends; e->name != 0; e++)
    {
        if ((strcmp(e->name, "loopback") == 0 && e != wanted) || menu.deviceCount == kMaxDevices)
            continue;
        if (e == wanted)
            menu.device = menu.deviceCount;
        deviceRows[menu.deviceCount] = e;
        deviceTexts[menu.deviceCount] = deviceText(e->name);
        menu.deviceCount++;
    }
    wantedPort = port != 0 ? port : config.midiPort(wanted->name);
    if (openDevice())
        return true;
    yiphopLog("yiphop: MIDI: %s could not be opened\n", wanted->name);
    return !fromFlag;
}

void HostMidiDevices::stop()
{
    closeDevice();
}

YiphopMidiMenu* yiphopMidiMenu()
{
    return &menu;
}

void yiphopMidiRefreshPorts()
{
    if (uart != 0)
        fillPorts();
}

void yiphopMidiDeviceChosen()
{
    if (uart == 0 || menu.device >= menu.deviceCount)
        return;
    wantedPort = settings->midiPort(chosen()->name);
    reopen();
    settings->setMidiBackend(chosen()->name);
}

void yiphopMidiPortChosen()
{
    if (uart == 0 || menu.port >= menu.portCount || isOff(chosen()))
        return;
    wantedPort = portNames[menu.port];
    reopen();
    settings->setMidiBackend(chosen()->name);
    settings->setMidiPort(chosen()->name, wantedPort);
}
