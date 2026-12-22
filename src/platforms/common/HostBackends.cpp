// The window, sound and MIDI backends built into this binary (HostBackends.h).
// The Makefile target says which ones with -DYIPHOP_SDL, -DYIPHOP_X11 and
// -DYIPHOP_DMEDIA (in WFLAGS); this file is compiled again at every link,
// so the tables always match the backends linked in. The default comes
// first: on IRIX the X11 window and dmedia sound, elsewhere SDL.
#include "HostBackends.h"

#ifdef YIPHOP_SDL
HostWindow* createSdlWindow();
HostAudio* createSdlAudio();
#endif
#ifdef YIPHOP_X11
HostWindow* createX11Window();
#endif
#ifdef YIPHOP_DMEDIA
HostAudio* createDmediaAudio();
#endif
HostMidiBackend* createMidiLoopback(const char* port);
HostMidiBackend* createNetMidi(const char* port);
#ifdef YIPHOP_COREMIDI
HostMidiBackend* createCoreMidi(const char* port);
#endif
#ifdef YIPHOP_LIBMD
HostMidiBackend* createLibmd(const char* port);
#endif

const HostWindowBackend hostWindowBackends[] = {
#ifdef __sgi
#ifdef YIPHOP_X11
    { "x11", createX11Window },
#endif
#ifdef YIPHOP_SDL
    { "sdl", createSdlWindow },
#endif
#else
#ifdef YIPHOP_SDL
    { "sdl", createSdlWindow },
#endif
#ifdef YIPHOP_X11
    { "x11", createX11Window },
#endif
#endif
    { "none", 0 },
    { 0, 0 },
};

const HostAudioBackend hostAudioBackends[] = {
#ifdef YIPHOP_DMEDIA
    { "dmedia", createDmediaAudio },
#endif
#ifdef YIPHOP_SDL
    { "sdl", createSdlAudio },
#endif
    { "none", 0 },
    { 0, 0 },
};

// No MIDI unless asked for. "loopback" is for tests: what yiphop sends comes
// back in, through the MIDI thread.
const HostMidiBackendEntry hostMidiBackends[] = {
    { "none", 0 },
#ifdef YIPHOP_COREMIDI
    { "coremidi", createCoreMidi },
#endif
#ifdef YIPHOP_LIBMD
    { "libmd", createLibmd },
#endif
    { "net", createNetMidi },
    { "loopback", createMidiLoopback },
    { 0, 0 },
};
