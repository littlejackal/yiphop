#ifndef HOST_NET_MIDI_H_
#define HOST_NET_MIDI_H_

// Network MIDI 2.0 over UDP (--midi net): MIDI Association and AMEI
// specification M2-124-UM. Our own code on BSD sockets, the same on macOS
// and IRIX, run on the MIDI thread (HostMidiThread.h); IPv4 only.
//
// yiphop is a Host: it listens on a UDP port (5673 unless --midi-port says
// otherwise) and accepts every invitation, without authentication. Given an
// address, it is also a Client: it invites that Host, again and again until
// it answers, and again after the session ends. --midi-port takes a comma-
// separated list: a number is the port to listen on (0: none), ADDRESS:PORT
// a Host to invite. For example "5674,192.168.1.6:5673".
//
// What the Tracker sends goes out to every session as UMPs (HostUmp.h), one
// UMP Data Command per wake of the thread, with the two before it repeated
// in the same packet (Forward Error Correction, as the specification
// recommends). Sent commands are kept for Retransmit Requests. With nothing
// to send, Zero Length UMP Data Commands follow, further and further apart.
// Received commands are taken in sequence order: duplicates are dropped;
// after a gap yiphop waits briefly for the missing ones, asks for them, and
// in the end goes on without them. Pings every few seconds; a session that
// stops answering is ended.
//
// Not done: discovery (mDNS), authentication, Session Reset sent by yiphop
// (it answers one).
#include "HostMidiBackends.h"

HostMidiBackend* createNetMidi(const char* port);

#endif
