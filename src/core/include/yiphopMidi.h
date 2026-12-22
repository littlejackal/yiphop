#ifndef YIPHOP_MIDI_H_
#define YIPHOP_MIDI_H_

#include <inttypes.h>

// yiphop: Config > MIDI > MIDI device and Port, how MIDI reaches the
// computer. The host (HostMidiDevices) fills this in and opens the devices;
// the menu shows the texts, sets device or port to the row chosen and calls
// the matching function. Main loop only.
struct YiphopMidiMenu
{
    uint8_t device; // rows chosen
    uint8_t port;
    uint8_t deviceCount; // at least 1
    uint8_t portCount;   // at least 1
    const char* const* deviceTexts;
    const char* const* portTexts;
};

// Always the same one; the texts stay valid.
YiphopMidiMenu* yiphopMidiMenu();

// Looks for ports again, before the list is shown.
void yiphopMidiRefreshPorts();

// Close what is open, open what the menu now says and save the choice. A
// device that cannot be opened stays chosen, with "Not available" as its
// port, and yiphop goes on without MIDI. Stop the sequencer first: what it
// sends then still goes to the old device.
void yiphopMidiDeviceChosen();
void yiphopMidiPortChosen();

#endif
