#ifndef HOST_MIDI_DEVICES_H_
#define HOST_MIDI_DEVICES_H_

class HostConfigManager;
class HostUartMidi;

// Which MIDI backend is open (HostBackends.h): opened at start from the
// settings file or --midi, and changed while running from Config > MIDI
// (yiphopMidi.h). Main loop only.
namespace HostMidiDevices
{
// name and port: --midi and --midi-port, or 0 for the settings file's. False
// (after logging why) if --midi names a backend that is unknown or cannot be
// opened; one from the settings file only leaves yiphop without MIDI.
bool start(HostUartMidi& midi, HostConfigManager& config, const char* name, const char* port);
// Sends what is still queued and closes the backend.
void stop();
} // namespace HostMidiDevices

#endif
