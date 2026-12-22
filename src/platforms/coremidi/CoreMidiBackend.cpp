// MIDI through CoreMIDI on macOS (--midi coremidi; HostMidi.h). yiphop
// always appears to other apps as a virtual source and destination called
// "yiphop"; with --midi-port NAME it also connects to the sources and
// destinations whose names contain NAME (case ignored): an interface, the
// IAC bus, a network session set up in Audio MIDI Setup. Its own endpoints
// match too, but only as a source, so --midi-port yiphop loops what yiphop
// sends back in through the MIDI server (for tests).
//
// CoreMIDI calls the input back on a thread of its own: the bytes go into a
// queue under a mutex, for receive() on the main loop. Sending is safe from
// any thread (yiphop sends from the audio thread and the main loop) and
// does not block, so no MIDI thread of yiphop's own is needed.
//
// This uses the MIDIPacketList calls, deprecated since macOS 11 in favour of
// the UMP ones (MIDIEventList) but still working; they carry MIDI 1.0 bytes
// as they are. The UMP calls can follow once yiphop has UMP code for the
// network backend.
#include "HostMidi.h"
#include "yiphopLog.h"

#include <CoreFoundation/CoreFoundation.h>
#include <CoreMIDI/CoreMIDI.h>
#include <pthread.h>
#include <string.h>
#include <strings.h>
#include <string>
#include <vector>

#pragma clang diagnostic ignored "-Wdeprecated-declarations"

namespace
{
std::string endpointName(MIDIEndpointRef endpoint)
{
    CFStringRef name = 0;
    if (MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &name) != noErr ||
        name == 0)
        return "";
    char buf[256];
    if (!CFStringGetCString(name, buf, sizeof(buf), kCFStringEncodingUTF8))
        buf[0] = 0;
    CFRelease(name);
    return buf;
}

// name contains port, case ignored.
bool nameMatches(const std::string& name, const char* port)
{
    size_t n = strlen(port);
    if (n == 0)
        return false;
    for (size_t i = 0; i + n <= name.size(); i++)
    {
        if (strncasecmp(name.c_str() + i, port, n) == 0)
            return true;
    }
    return false;
}

class CoreMidiBackend : public HostMidiBackend
{
  public:
    CoreMidiBackend();
    virtual ~CoreMidiBackend() { close(); }
    bool open(const char* port);
    virtual void send(const uint8_t* bytes, size_t count);
    virtual void receive(std::vector<uint8_t>& out);
    virtual void close();

  private:
    static void readProc(const MIDIPacketList* list, void* self, void* source);
    void received(const MIDIPacketList* list);

    MIDIClientRef client;
    MIDIEndpointRef virtualSource;
    MIDIEndpointRef virtualDestination;
    MIDIPortRef inPort;
    MIDIPortRef outPort;
    std::vector<MIDIEndpointRef> destinations; // matched, sent to with outPort
    pthread_mutex_t lock;
    std::vector<uint8_t> inQueue; // lock
};

CoreMidiBackend::CoreMidiBackend()
    : client(0), virtualSource(0), virtualDestination(0), inPort(0), outPort(0)
{
    pthread_mutex_init(&lock, 0);
}

bool CoreMidiBackend::open(const char* port)
{
    OSStatus err = MIDIClientCreate(CFSTR("yiphop"), 0, 0, &client);
    if (err != noErr)
    {
        yiphopLog("yiphop: CoreMIDI: cannot create a client (%d)\n", (int)err);
        return false;
    }
    if (MIDISourceCreate(client, CFSTR("yiphop"), &virtualSource) != noErr ||
        MIDIDestinationCreate(client, CFSTR("yiphop"), readProc, this, &virtualDestination) !=
          noErr ||
        MIDIInputPortCreate(client, CFSTR("yiphop in"), readProc, this, &inPort) != noErr ||
        MIDIOutputPortCreate(client, CFSTR("yiphop out"), &outPort) != noErr)
    {
        yiphopLog("yiphop: CoreMIDI: cannot create yiphop's ports\n");
        close();
        return false;
    }
    yiphopLog("yiphop: CoreMIDI: other apps see yiphop as a source and destination\n");
    if (port == 0)
        return true;

    int connected = 0;
    ItemCount sources = MIDIGetNumberOfSources();
    for (ItemCount i = 0; i < sources; i++)
    {
        MIDIEndpointRef source = MIDIGetSource(i);
        std::string name = endpointName(source);
        if (nameMatches(name, port) && MIDIPortConnectSource(inPort, source, 0) == noErr)
        {
            yiphopLog("yiphop: CoreMIDI: MIDI in from \"%s\"\n", name.c_str());
            connected++;
        }
    }
    ItemCount count = MIDIGetNumberOfDestinations();
    for (ItemCount i = 0; i < count; i++)
    {
        MIDIEndpointRef destination = MIDIGetDestination(i);
        if (destination == virtualDestination)
            continue; // sending to ourselves would come back in twice
        std::string name = endpointName(destination);
        if (nameMatches(name, port))
        {
            destinations.push_back(destination);
            yiphopLog("yiphop: CoreMIDI: MIDI out to \"%s\"\n", name.c_str());
            connected++;
        }
    }
    if (connected == 0)
        yiphopLog("yiphop: CoreMIDI: no source or destination called \"%s\"\n", port);
    return true;
}

void CoreMidiBackend::close()
{
    if (client != 0)
    {
        // Disposing of the client disposes of its ports and endpoints.
        MIDIClientDispose(client);
        client = 0;
        virtualSource = virtualDestination = 0;
        inPort = outPort = 0;
        destinations.clear();
    }
}

void CoreMidiBackend::send(const uint8_t* bytes, size_t count)
{
    if (client == 0 || count == 0)
        return;
    // On the stack: no allocation on the audio thread.
    Byte buffer[512];
    MIDIPacketList* list = (MIDIPacketList*)buffer;
    MIDIPacket* packet = MIDIPacketListInit(list);
    packet = MIDIPacketListAdd(list, sizeof(buffer), packet, 0, count, bytes);
    if (packet == 0)
        return; // more than one send's worth: never happens for MIDI 1.0 messages
    MIDIReceived(virtualSource, list);
    for (size_t i = 0; i < destinations.size(); i++)
        MIDISend(outPort, destinations[i], list);
}

void CoreMidiBackend::receive(std::vector<uint8_t>& out)
{
    pthread_mutex_lock(&lock);
    if (!inQueue.empty())
    {
        out.insert(out.end(), inQueue.begin(), inQueue.end());
        inQueue.clear();
    }
    pthread_mutex_unlock(&lock);
}

// CoreMIDI's thread.
void CoreMidiBackend::readProc(const MIDIPacketList* list, void* self, void* source)
{
    (void)source;
    ((CoreMidiBackend*)self)->received(list);
}

void CoreMidiBackend::received(const MIDIPacketList* list)
{
    pthread_mutex_lock(&lock);
    const MIDIPacket* packet = &list->packet[0];
    for (UInt32 i = 0; i < list->numPackets; i++)
    {
        inQueue.insert(inQueue.end(), packet->data, packet->data + packet->length);
        packet = MIDIPacketNext(packet);
    }
    pthread_mutex_unlock(&lock);
}
} // namespace

HostMidiBackend* createCoreMidi(const char* port)
{
    CoreMidiBackend* backend = new CoreMidiBackend;
    if (!backend->open(port))
    {
        delete backend;
        return 0;
    }
    return backend;
}
