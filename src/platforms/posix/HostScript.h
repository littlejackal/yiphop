#ifndef HOST_SCRIPT_H_
#define HOST_SCRIPT_H_

#include <inttypes.h>
#include <string>
#include <vector>

class HostPlatform;
class HostInput;

// Timed input for tests (--input-script FILE). One action per line, times in
// milliseconds after start-up; # starts a comment:
//
//   2000 tap button 11      press and release (after 100 ms) button 11
//   2500 press button 29    hold button 29 (Shift) ...
//   2600 release button 29
//   3000 tap pad 12
//   3500 encoder -3         turn the encoder
//   4000 key alt+m          press and release (after 100 ms) a key, through
//                           the keyboard map (HostKeyMap names: q, space,
//                           f1, ctrl+c, ...), as if typed
//   5000 midi 90 3c 64      MIDI in (hex bytes, any number), as if it came
//                           from the MIDI backend (HostMidi.h)
//   8000 screenshot a.png   save the screen as it is then
//   +500 tap button 22      500 ms after the line above
//   9000 quit
//
// Button and pad numbers are the firmware's (interfaceDefs.h);
// docs/INPUT-SCRIPTS.md lists them.
class HostScript
{
  public:
    HostScript(HostPlatform& platform, HostInput& input);
    bool load(const char* path);
    // Runs what is due; returns false once a quit action has run.
    bool update(uint32_t elapsedMs);
    // The files the screen is to be saved to now, if any; clears the list.
    void takeScreenshots(std::vector<std::string>& files);

  private:
    enum Kind
    {
        kPress,
        kRelease,
        kEncoder,
        kKeyDown,
        kKeyUp,
        kMidi,
        kScreenshot,
        kQuit
    };
    struct Action
    {
        uint32_t ms;
        Kind kind;
        bool pad;
        int value;
        int modifiers; // kKeyDown, kKeyUp: HostKeyMap modifiers
        size_t midiFirst; // kMidi: value bytes from midiBytes[midiFirst]
        size_t file; // kScreenshot: index in files
    };
    std::vector<std::string> files;
    std::vector<std::string> screenshotsDue;
    std::vector<uint8_t> midiBytes;
    HostPlatform& platform;
    HostInput& input;
    void sendKey(int key, bool down);
    std::vector<Action> actions;
    size_t next;
};

#endif
