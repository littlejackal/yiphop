#ifndef HOST_BACKENDS_H_
#define HOST_BACKENDS_H_

#include <string.h>

class HostWindow;
class HostAudio;
class HostMidiBackend;

// The window and sound backends built into this binary, chosen at run time
// with --video and --audio. The tables are in HostBackends.cpp, built
// from the target's -DYIPHOP_<NAME> flags: the default first, then the
// others, then "none" (create is 0), then an entry with a null name.
struct HostWindowBackend
{
    const char* name;
    HostWindow* (*create)();
};

struct HostAudioBackend
{
    const char* name;
    HostAudio* (*create)();
};

// MIDI (--midi): create opens the backend, connected to the ports whose
// names contain port (--midi-port; 0: none, where that means anything), and
// returns 0 (after logging why) if it cannot. The default, "none", comes
// first here.
struct HostMidiBackendEntry
{
    const char* name;
    HostMidiBackend* (*create)(const char* port);
};

extern const HostWindowBackend hostWindowBackends[];
extern const HostAudioBackend hostAudioBackends[];
extern const HostMidiBackendEntry hostMidiBackends[];

// The entry called name, or 0 if this build has none.
template <class Backend>
const Backend* findHostBackend(const Backend* table, const char* name)
{
    for (; table->name != 0; table++)
    {
        if (strcmp(table->name, name) == 0)
            return table;
    }
    return 0;
}

#endif
