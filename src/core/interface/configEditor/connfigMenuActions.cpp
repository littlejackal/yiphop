
#include <inttypes.h>
#include <string.h>

#include "configEditor/configEditor.h"
#include "configEditor/configMenu.h"

#include "fileManager.h"

#include "mtAudioEngine.h"
#include "mtPadBoard.h"

#include "Platform.h"
#include "configEditor/configMenuActions.h"
#include "ThemeManager.h"
#ifdef YIPHOP_POSIX
#include "yiphopMidi.h"
#endif

#include "Tracker.h"
#include "core/interface.h"
#include "masterParams/masterParams.h"
#include "mtSequencer.h"
#include "patternEditor/patternEditor.h"
#include "performanceMode/performanceEngine.h"
#include "performanceMode/performanceMode.h"
#include "songEditor/songEditor.h"

// device startup actions after Config read
void initConfigValuesAfterReadConfig()
{
    setDisplayBrightness();
}

// reset config actions
void restartConfigAllActions()
{
    setDisplayBrightness();
    setPadsBrightness();

    setPadBoardValues();

    setAntialiasingEnable();

    setMetronomValues();
}

void setDisplayBrightness()
{
    if (mtConfig.general.dispBrightness > 2)
        mtConfig.general.dispBrightness = 2;

    switch (mtConfig.general.dispBrightness)
    {
        case 0: display.setBacklightBrightness(20); break;
        case 1: display.setBacklightBrightness(50); break;
        case 2: display.setBacklightBrightness(128); break;
        default: break;
    }
}

void setDisplayTheme()
{
    if (mtConfig.general.theme >= ThemeManager::getThemeCount())
        mtConfig.general.theme = kOriginal;
    ThemeManager::applyTheme(mtConfig.general.theme);
    mtInterface.deactivateModule(&configEditor);
    mtInterface.activateModule(&configEditor, 0);
}

void setDisplayFont()
{
    if (mtConfig.general.font >= ThemeManager::getFontCount())
        mtConfig.general.font = 0;
    ThemeManager::applyFont(mtConfig.general.font);
    mtInterface.deactivateModule(&configEditor);
    mtInterface.activateModule(&configEditor, 0);
}

#ifdef YIPHOP_POSIX
// yiphop: stopping first sends the note offs to the old device, and ends
// notes held from it.
void setMidiDevice()
{
    sequencer.stop();
    yiphopMidiDeviceChosen();
    refreshMidiMenuOptions();
}

void setMidiPort()
{
    sequencer.stop();
    yiphopMidiPortChosen();
    refreshMidiMenuOptions();
}
#endif

void setPadsBrightness()
{
    if (mtConfig.general.padsBrightness > 2)
        mtConfig.general.padsBrightness = 2;

    mtConfig.values.padsLightBack =
      (PADS_LIGHT_BACK_DEFAULT * (mtConfig.general.padsBrightness + 1)) / 3;
    mtConfig.values.padsLightFront =
      (PADS_LIGHT_FRONT_DEFAULT * (mtConfig.general.padsBrightness + 1)) / 3;
    mtConfig.values.padsLightBackDim =
      ((PADS_LIGHT_BACK_DEFAULT / 2) * (mtConfig.general.padsBrightness + 1)) / 3;
}

void setPadBoardValues()
{
    mtPadBoard.setPadNotes(mtProject.values.padBoardScale,
                           mtProject.values.padBoardNoteOffset,
                           mtProject.values.padBoardRootNote);
    newFileManager.setProjectStructChanged();
}

void setAntialiasingEnable()
{
    engine.setInterpolationEnable(mtProject.values.antialiasingEnable);
    newFileManager.setProjectStructChanged();
}

void setLimiterMode()
{
    engine.setLimiterAttack(mtProject.values.limiterAttack);
    engine.setLimiterRelease(mtProject.values.limiterRelease);
    newFileManager.setProjectStructChanged();
}

void setSendsMode()
{
    engine.refreshAllSends();
    newFileManager.setProjectStructChanged();
}

void setHeadroomMode()
{
    engine.setHeadroomEnable((bool)mtProject.values.isHeadroomEnabled);
    newFileManager.setProjectStructChanged();
}

void setSnapToZeroMode()
{
    engine.setSnapToZeroEnable((bool)mtProject.values.isSnapToZeroEnabled);
    newFileManager.setProjectStructChanged();
}

void applyProjectMaxTracks()
{
    if (mtProject.values.maxTracksMode >= kMaxTracksModeCount)
    {
        mtProject.values.maxTracksMode = kMaxTracksModeDefault;
    }

    const uint8_t maxTracks = getProjectMaxTracks();

    sequencer.onMaxTracksChanged(maxTracks);

    for (uint8_t tr = 0; tr < kSampleTracks; tr++)
    {
        engine.muteTrack(tr, isSampleTrackMutedOrHidden(tr) ? 1 : 0);
        if (tr >= maxTracks)
        {
            instrumentPlayer[tr].noteOff();
        }
    }

    performance.disarmHiddenTracks(maxTracks);
    performanceMode.onMaxTracksChanged(maxTracks);
    patternEditor.onMaxTracksChanged(maxTracks);
    songEditor.onMaxTracksChanged(maxTracks);
    masterParams.onMaxTracksChanged(maxTracks);
}

void setMaxTracks()
{
    applyProjectMaxTracks();
    newFileManager.setProjectStructChanged();
}

void setMetronomValues()
{
    // wlaczenie wylaczenie metronomu
    // aktualizajca metrum
    // volume mozna brac pod uwage na bierzaco tam gdzie przetwarzanie metronomu

    // mtConfig.metronome.state;
    // mtConfig.metronome.timeSignature;
}

void setSlaveClockCompValue()
{
    sequencer.setExternalClockComp(mtConfig.midi.slaveClockComp);
}

void resetConfigShowPopup()
{
    configEditor.showResetConfigPopout();
    configEditor.ip->blockAllInputsExcept(interfaceButton6, interfaceButton7);
}

void checkFuncitonKey(int key)
{
    for (int idx = 0; idx < 8; idx++)
    {
        if (idx != key && mtConfig.interface.functionKeysBinding[idx] ==
                            mtConfig.interface.functionKeysBinding[key])
        {
            int firstFreeFunction = 0;
            bool assigned;

            for (uint8_t functionIdx = 0; functionIdx < kMenuModulesCount; functionIdx++)
            {
                assigned = false;
                for (uint8_t keyIdx = 0; keyIdx < 8; keyIdx++)
                {
                    if (mtConfig.interface.functionKeysBinding[keyIdx] == functionIdx)
                    {
                        assigned = true;
                    }
                }

                if (!assigned)
                {
                    firstFreeFunction = functionIdx;
                    break;
                }
            }

            mtConfig.interface.functionKeysBinding[idx] = firstFreeFunction;
        }
    }
}

void setFunctionKey1()
{
    checkFuncitonKey(0);
}

void setFunctionKey2()
{
    checkFuncitonKey(1);
}

void setFunctionKey3()
{
    checkFuncitonKey(2);
}

void setFunctionKey4()
{
    checkFuncitonKey(3);
}

void setFunctionKey5()
{
    checkFuncitonKey(4);
}

void setFunctionKey6()
{
    checkFuncitonKey(5);
}

void setFunctionKey7()
{
    checkFuncitonKey(6);
}

void setFunctionKey8()
{
    checkFuncitonKey(7);
}
