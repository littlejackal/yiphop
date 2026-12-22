#ifndef HOST_UMP_H_
#define HOST_UMP_H_

// Universal MIDI Packets (UMP, MIDI 2.0's message format) and the MIDI 1.0
// bytes the Tracker sends and reads, for the network MIDI backend
// (HostNetMidi.h). Words are 32-bit, in the host's byte order.
//
// Out: channel voice messages become MIDI 1.0 channel voice UMPs (message
// type 2), system real-time and common messages type 1; SysEx is skipped,
// as the Tracker's MIDI library does.
//
// In: types 1 and 2 as they are; MIDI 2.0 channel voice messages (type 4)
// by the UMP specification's default translation to MIDI 1.0 (values cut
// down by shifting; a note on never ends up with velocity 0; RPN and NRPN as
// four controllers; program change with its bank as two bank selects
// first). Other types, and type 4 messages MIDI 1.0 has nothing for, are
// skipped. Every group is read: the Tracker has one MIDI port.
#include <inttypes.h>
#include <stddef.h>
#include <vector>

// Bytes in a MIDI 1.0 message with this status byte, the status byte
// included; 0 for data bytes, SysEx and undefined status bytes.
int midi1MessageLength(uint8_t status);

// Words in a UMP whose first word is word (1 to 4), by its message type.
int umpWords(uint32_t word);

// Appends the UMPs for MIDI 1.0 bytes (whole messages; running status is
// followed) on group.
void midi1ToUmp(const uint8_t* bytes, size_t count, std::vector<uint32_t>& out,
                unsigned group = 0);

// Appends the MIDI 1.0 bytes for UMPs (whole UMPs; a UMP cut short at the
// end is dropped).
void umpToMidi1(const uint32_t* words, size_t count, std::vector<uint8_t>& out);

#endif
