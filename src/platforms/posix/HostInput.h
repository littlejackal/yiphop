#ifndef HOST_INPUT_H_
#define HOST_INPUT_H_

#include "HostWindow.h"

class HostPlatform;
class HostKeyMap;

// Turns window events into Tracker input: keys work the controls the key
// map (HostKeyMap) gives them, the mouse wheel is the encoder, and a click
// on the panel presses the control there. docs/DESKTOP-KEYS.md has the
// default keys.
class HostInput
{
  public:
    // panel: whether the key panel is shown, so clicks on it work. keys:
    // which key works which control (kept, not copied).
    HostInput(HostPlatform& platform, bool panel, const HostKeyMap& keys);

    // Returns false when the user asked to quit.
    bool handle(const HostInputEvent& event);

  private:
    HostPlatform& platform;
    const HostKeyMap& keys;
    bool alt;
    bool control;
    bool panel;
    int mouseTarget; // what the mouse holds: as keyTarget
    // What each key pressed, so its release matches even if a modifier
    // changed in between: a HostKeyMap target, or -1.
    int keyTarget[256];
};

#endif
