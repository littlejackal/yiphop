#include "HostMidi.h"

#include <string.h>

namespace
{
// Data bytes after a status byte, 0x80-0xFF; -1: not a message the
// Tracker reads (SysEx, undefined, real time).
int dataBytes(uint8_t status)
{
    if (status < 0xF0)
    {
        uint8_t type = status & 0xF0;
        return (type == 0xC0 || type == 0xD0) ? 1 : 2;
    }
    switch (status)
    {
        case 0xF1: // time code quarter frame
        case 0xF3: // song select
            return 1;
        case 0xF2: // song position
            return 2;
        case 0xF6: // tune request
            return 0;
        default:
            return -1;
    }
}
} // namespace

HostMidiParser::HostMidiParser()
{
    reset();
}

void HostMidiParser::reset()
{
    status = 0;
    have = 0;
    need = 0;
    inSysEx = false;
}

bool HostMidiParser::feed(uint8_t byte, const UartMidi::MidiReceiveActions& actions)
{
    if (byte >= 0xF8)
    {
        // Real time: may come between any two bytes, and leaves the message
        // being read alone.
        switch (byte)
        {
            case 0xF8:
                if (actions.clock)
                    actions.clock();
                break;
            case 0xFA:
                if (actions.start)
                    actions.start();
                break;
            case 0xFB:
                if (actions.continueMessage)
                    actions.continueMessage();
                break;
            case 0xFC:
                if (actions.stop)
                    actions.stop();
                break;
            default:
                break;
        }
        return true;
    }
    if (byte >= 0x80)
    {
        // Any other status byte ends a SysEx, and a system common message
        // (0xF0-0xF7) cancels running status.
        inSysEx = byte == 0xF0;
        have = 0;
        need = dataBytes(byte);
        status = need >= 0 ? byte : 0;
        if (need == 0)
        {
            status = 0;
            return true; // tune request: nothing to do
        }
        return false;
    }
    if (inSysEx || status == 0)
        return false;
    data[have++] = byte;
    if (have < need)
        return false;
    dispatch(actions);
    have = 0;
    if (status >= 0xF0)
        status = 0; // no running status for system common
    return true;
}

void HostMidiParser::dispatch(const UartMidi::MidiReceiveActions& actions)
{
    uint8_t channel = (uint8_t)((status & 0x0F) + 1);
    switch (status & 0xF0)
    {
        case 0x90:
            if (data[1] == 0)
            {
                if (actions.noteOff)
                    actions.noteOff(channel, data[0], 0);
            }
            else if (actions.noteOn)
            {
                actions.noteOn(channel, data[0], data[1]);
            }
            break;
        case 0x80:
            if (actions.noteOff)
                actions.noteOff(channel, data[0], data[1]);
            break;
        case 0xB0:
            if (actions.controlChange)
                actions.controlChange(channel, data[0], data[1]);
            break;
        case 0xC0:
            if (actions.programChange)
                actions.programChange(channel, data[0]);
            break;
        case 0xF0:
            if (status == 0xF2 && actions.songPosition)
                actions.songPosition((unsigned)data[0] | ((unsigned)data[1] << 7));
            break;
        default:
            break; // aftertouch, pitch bend: the Tracker takes none
    }
}

HostUartMidi::HostUartMidi()
    : backend(0), timer(0), log(0), inNext(0)
{
    memset(&actions, 0, sizeof(actions));
}

void HostUartMidi::setBackend(HostMidiBackend* b)
{
    backend = b;
}

void HostUartMidi::setTimer(Timer* t)
{
    timer = t;
}

bool HostUartMidi::openLog(const char* path)
{
    if (strcmp(path, "-") == 0)
        log = stdout;
    else
        log = fopen(path, "w");
    return log != 0;
}

void HostUartMidi::inject(const uint8_t* bytes, size_t count)
{
    injected.insert(injected.end(), bytes, bytes + count);
}

bool HostUartMidi::isReadAvailable()
{
    if (inNext == in.size())
    {
        in.clear();
        inNext = 0;
    }
    if (backend != 0)
        backend->receive(in);
    if (!injected.empty())
    {
        in.insert(in.end(), injected.begin(), injected.end());
        injected.clear();
    }
    return inNext < in.size();
}

// Like the Tracker's MIDI library: reads bytes until one message is
// complete or none are left.
void HostUartMidi::read()
{
    while (inNext < in.size())
    {
        uint8_t byte = in[inNext++];
        if (log != 0)
        {
            if (byte >= 0xF8)
            {
                logLine("in", &byte, 1);
            }
            else
            {
                if (byte >= 0x80)
                    logIn.clear();
                logIn.push_back(byte);
            }
        }
        if (parser.feed(byte, actions))
        {
            if (log != 0 && byte < 0xF8)
            {
                logLine("in", &logIn[0], logIn.size());
                logIn.clear();
            }
            return;
        }
    }
}

void HostUartMidi::logLine(const char* way, const uint8_t* bytes, size_t count)
{
    fprintf(log, "%lu %s", timer != 0 ? (unsigned long)timer->millis() : 0UL, way);
    for (size_t i = 0; i < count; i++)
        fprintf(log, " %02X", bytes[i]);
    fprintf(log, "\n");
    fflush(log);
}

void HostUartMidi::send(const uint8_t* bytes, size_t count)
{
    if (log != 0)
        logLine("out", bytes, count);
    if (backend != 0)
        backend->send(bytes, count);
}

// As the Tracker's MIDI library: channels 1-16 (others are dropped), data
// bytes masked to 7 bits, no running status.
void HostUartMidi::sendChannel(uint8_t type, uint8_t channel, uint8_t a, uint8_t b, size_t count)
{
    if (channel < 1 || channel > 16)
        return;
    uint8_t bytes[3];
    bytes[0] = (uint8_t)(type | (channel - 1));
    bytes[1] = (uint8_t)(a & 0x7F);
    bytes[2] = (uint8_t)(b & 0x7F);
    send(bytes, count);
}

void HostUartMidi::sendRealTime(MessageType messageType)
{
    uint8_t byte = (uint8_t)messageType;
    if (byte >= 0xF8)
        send(&byte, 1);
}

void HostUartMidi::sendControlChange(uint8_t index, uint8_t value, uint8_t channel)
{
    sendChannel(0xB0, channel, index, value, 3);
}

void HostUartMidi::sendProgramChange(uint8_t programNumber, uint8_t channel)
{
    sendChannel(0xC0, channel, programNumber, 0, 2);
}

void HostUartMidi::sendAfterTouch(uint8_t velocity, uint8_t channel)
{
    sendChannel(0xD0, channel, velocity, 0, 2);
}

void HostUartMidi::sendPolyPressure(uint8_t note, uint8_t value, uint8_t channel)
{
    sendChannel(0xA0, channel, note, value, 3);
}

// value: -8192 to 8191, 0 = centre.
void HostUartMidi::sendPitchBend(int value, uint8_t channel)
{
    if (value < -8192)
        value = -8192;
    if (value > 8191)
        value = 8191;
    unsigned bend = (unsigned)(value + 8192);
    sendChannel(0xE0, channel, (uint8_t)(bend & 0x7F), (uint8_t)(bend >> 7), 3);
}

void HostUartMidi::sendNoteOn(uint8_t note, uint8_t velocity, uint8_t channel)
{
    sendChannel(0x90, channel, note, velocity, 3);
}

void HostUartMidi::sendNoteOff(uint8_t note, uint8_t velocity, uint8_t channel)
{
    sendChannel(0x80, channel, note, velocity, 3);
}

void HostUartMidi::init()
{
    parser.reset();
}

// The Tracker passes a struct on its stack: keep a copy.
void HostUartMidi::setReceiveActions(MidiReceiveActions* receiveActions)
{
    if (receiveActions != 0)
        actions = *receiveActions;
}

void HostUartMidi::setReceiveNoteOnAction(void (*action)(uint8_t, uint8_t, uint8_t))
{
    actions.noteOn = action;
}
