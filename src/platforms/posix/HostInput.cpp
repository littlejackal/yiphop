#include "HostInput.h"

#include "HostKeyMap.h"
#include "HostPanel.h"
#include "HostPlatform.h"
#include "core/interfaceDefs.h"

#include <string.h>

void onPotChange(uint8_t n, int16_t value);

namespace
{
typedef HostInputEvent E;

} // namespace

HostInput::HostInput(HostPlatform& platform_, bool panel_, const HostKeyMap& keys_)
    : platform(platform_),
      keys(keys_),
      alt(false),
      control(false),
      panel(panel_),
      mouseTarget(-1)
{
    for (int i = 0; i < 256; i++)
        keyTarget[i] = -1;
}

bool HostInput::handle(const HostInputEvent& e)
{
    uint32_t now = platform.getTimer()->millis();
    HostSwitchGroup& buttons = platform.getHostButtons();
    HostSwitchGroup& pads = platform.getHostPads();

    switch (e.type)
    {
        case E::kQuit:
            return false;

        case E::kKeyPress:
        {
            if (e.key == E::kKeyAlt)
                alt = true;
            if (e.key == E::kKeyControl)
                control = true;
            if (e.key < 0 || e.key >= 256)
                break;
            int target = keys.lookup(e.key, (alt ? HostKeyMap::kAlt : 0) | (control ? HostKeyMap::kCtrl : 0));
            if (target == HostKeyMap::kQuit)
                return false;
            if (e.repeat || target == HostKeyMap::kNone)
                break;
            if (target == HostKeyMap::kEncoderUp || target == HostKeyMap::kEncoderDown)
            {
                onPotChange(interfacePot0, target == HostKeyMap::kEncoderUp ? 1 : -1);
                break;
            }
            keyTarget[e.key] = target;
            if (target >= HostKeyMap::kPad)
                pads.press(target - HostKeyMap::kPad, now);
            else
                buttons.press(target, now);
            break;
        }

        case E::kKeyRelease:
        {
            if (e.key == E::kKeyAlt)
                alt = false;
            if (e.key == E::kKeyControl)
                control = false;
            if (e.key < 0 || e.key >= 256)
                break;
            int target = keyTarget[e.key];
            keyTarget[e.key] = -1;
            if (target >= HostKeyMap::kPad)
                pads.release(target - HostKeyMap::kPad);
            else if (target >= 0)
                buttons.release(target);
            break;
        }

        case E::kWheel:
            onPotChange(interfacePot0, (int16_t)e.wheel);
            break;

        case E::kMouseDown:
        {
            if (e.button != 1 || mouseTarget >= 0)
                break;
            HostPanel::Target t = HostPanel::hitTest(e.x, e.y);
            // Without the panel only the screen's own label bar is there.
            if (!panel && !(t.kind == HostPanel::kHitButton && e.y < 480))
                break;
            if (t.kind == HostPanel::kHitButton)
            {
                mouseTarget = t.index;
                buttons.press(t.index, now);
            }
            else if (t.kind == HostPanel::kHitPad)
            {
                mouseTarget = HostKeyMap::kPad + t.index;
                pads.press(t.index, now);
            }
            else if (t.kind == HostPanel::kHitEncoder)
            {
                onPotChange(interfacePot0, (int16_t)t.index);
            }
            break;
        }

        case E::kMouseUp:
            if (e.button == 1 && mouseTarget >= 0)
            {
                if (mouseTarget >= HostKeyMap::kPad)
                    pads.release(mouseTarget - HostKeyMap::kPad);
                else
                    buttons.release(mouseTarget);
                mouseTarget = -1;
            }
            break;

        default:
            break;
    }
    return true;
}
