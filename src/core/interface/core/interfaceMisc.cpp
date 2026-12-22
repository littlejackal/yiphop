#include <inttypes.h>
#include "core/interface.h"

#include "projectEditor/projectEditor.h"

#include "fileManager.h"
#include "songTimer.h"

#include "Platform.h"
#include <display.h>
#include <mtAudioExport.h>

elapsedMillis screenRefreshTimer;

// extern cProjectEditor* PE;
extern void changeVolume(int16_t value);

static const char* noSdText = "Please insert SD card to continue";

//==================================================================================================
//============================= LADOWANIE PROJEKTU PRZY STARCE =====================================
//==================================================================================================
void Interface::openStartupProject()
{
    if (!newFileManager.openProjectFromWorkspace())
    {
        openNewProject();
    }
}

uint8_t Interface::detectProjectLoadState()
{

    uint8_t startStatus = newFileManager.getStatus();

    if (startStatus != fmLoadEnd)
    {
        if (startStatus >= fmError)
        {
            newFileManager.clearStatus();

            openNewProject();
        }

        return 0;
    }

    if (startProjectLoadingProgress < 100)
        return 0;

    newFileManager.clearStatus();

    // taski na koniec otwierania projektu startowego
    fileManagerPopupEnabled = 1;

    return 1;
}

void Interface::openNewProject()
{
    newFileManager.createNewProjectInWorkspace();
    newFileManager.openProjectFromWorkspace();
}
//=====================================================================================
//============================== START SCREEN =========================================
//=====================================================================================
void Interface::initStartScreen()
{
    strControlProperties prop;
    prop.x = 190;
    prop.y = 280;
    prop.style = 0; // controlStyleShow;
    prop.h = 100;
    prop.w = 420;

    prop.data = interfaceGlobals.currentFirmwareVersion;
    startScreenControl = display.createControl<cStartScreen>(&prop);

    minStartTimeCounter = 0;
    startProjectLoadingProgress = 0;

    display.setControlShow(startScreenControl);
    display.setControlValue(startScreenControl, startProjectLoadingProgress);
    display.setControlText(startScreenControl, projectLoadText);
    display.refreshControl(startScreenControl);

    // uiFM.setButtonObj(interfaceButton7, buttonPress, functHide);
}

void Interface::refreshStartScreen()
{
    if (screenRefreshTimer < 40)
        return;
    screenRefreshTimer = 0;

    startProjectLoadingProgress = newFileManager.getProgress();

    // spowolnienie jesli start szybciej niz ~ 2 sek
    if (startProjectLoadingProgress > minStartTimeCounter * 2)
        startProjectLoadingProgress = minStartTimeCounter * 2;
    minStartTimeCounter++;

    if (fileManagerLastProgress == startProjectLoadingProgress && fileManagerLastProgress < 100)
    {
        noProgressChangeCounter++;

        if (noProgressChangeCounter > 5)
        {
            startProjectLoadingProgress = fileManagerLastProgress + 1;
        }
    }

    if (fileManagerLastProgress < startProjectLoadingProgress)
    {
        noProgressChangeCounter = 0;
        fileManagerLastProgress = startProjectLoadingProgress;

        display.setControlShow(startScreenControl);
        display.setControlValue(startScreenControl, startProjectLoadingProgress);
        display.setControlText(startScreenControl, projectLoadText);
        display.refreshControl(startScreenControl);
    }
}

void Interface::hideStartScreen()
{
    display.setControlHide(startScreenControl);
    display.refreshControl(startScreenControl);
}

void Interface::destroyStartScreen()
{
    display.destroyControl(startScreenControl);
    startScreenControl = -1;
}

//=====================================================================================
//========================== AKTYWACJA INTERFEJSU =====================================
//=====================================================================================
void Interface::activateInterface()
{
    //	hideDisplayNoSdCard();
    //
    noSdTextControl = -1;
    display.destroyModulesControls();

    interfaceGlobals.refreshFileExplorer = true;
    uint8_t state = 1;
    interfaceEnvents(eventToggleActiveModule, 0, 0, &state);

    specialScreenMode = specialScreenModeDisabled;
}

//=====================================================================================
//========================= DEAKTYWACJA INTERFEJSU ==================================
//=====================================================================================

void Interface::activateNoSdScreen()
{
    uint8_t state = 0;
    interfaceEnvents(eventToggleActiveModule, 0, 0, &state);

    hideDisplayNoSdCard();
    display.destroyControl(descriptionTextBox);
    descriptionTextBox = -1;
    showDisplayNoSdCard();

    specialScreenMode = noSdCardScreenMode;
}

//=====================================================================================
//========================= EKRAN BRAKU KARTY SD ======================================
//=====================================================================================
void Interface::showDisplayNoSdCard()
{
    strControlProperties prop;
    prop.x = 400;
    prop.y = 240;
    prop.w = 240;
    prop.h = 25;
    prop.colors = display.getTheme().noSdInfoTextColors;
    prop.style = (controlStyleCenterY | controlStyleCenterX);
    noSdTextControl = display.createControl<cSimpleText>(&prop);

    display.setControlText(noSdTextControl, noSdText);
    display.setControlShow(noSdTextControl);
    display.refreshControl(noSdTextControl);
}

void Interface::hideDisplayNoSdCard()
{
    display.destroyControl(noSdTextControl);
    noSdTextControl = -1;
}

// takie różne globalne rzeczy
void Interface::commonThingsUpdate()
{
    if (songTimer.enabled)
    {
        songTimer.refresh();
    }

    titleBar.refresh();

    if (fileManagerPopupEnabled)
    {
        uint8_t managerStatus = newFileManager.getStatus();

        if (managerStatus > fmIdle && managerStatus < fmLoadEnd)
        {
            int8_t text_index = -1;

            switch (managerStatus)
            {
                case fmBrowsingSamples: text_index = 1; break;
                case fmImportingSamplesToWorkspace: text_index = 4; break;
                case fmCopyingInstrumentsInWorkspace: text_index = 5; break;
                case fmDeleteingInstruments: text_index = 6; break;
                case fmPreviewSampleFromSd: break;
                case fmLoadingProjectfromWorkspace: text_index = 8; break;
                case fmLoadingProjectFromProjects: text_index = 9; break;
                case fmSavingProjectToWorkspace: break;
                case fmSavingProjectToProjects: text_index = 11; break;
                case fmLoadingPatternFromWorkspace: break;
                case fmExportingSoundSong: text_index = 13; break;
                case fmExportingSoundSongStems: text_index = 14; break;
                case fmExportingSoundPattern: text_index = 15; break;
                case fmExportingSoundPatternStems: text_index = 16; break;
                case fmExportingSoundRenderSelection: text_index = 17; break;
                case fmExportingProjectSamples: text_index = 24; break;
                case fmSavingRecordedSound: text_index = 18; break;
                case fmSavingImportingRecordedSound: text_index = 19; break;
                case fmImportingSampleFromSampleEditor: text_index = 20; break;
                case fmImportingMod: text_index = 21; break;
                case fmExportingMod: text_index = 22; break;
                case fmReloadingSamples: text_index = 23; break;
                default: text_index = 0; break;
            }

            if (fileManagerPopupState == 0 ||
                (text_index >= 0 && fileManagerPopupState != text_index)) // pokaz popup
            {
                if (text_index >= 0)
                {
                    fileManagerPopupState = text_index;
                    fileManagerLastProgress = 0;
                    noProgressChangeCounter = 0;
                    mtPopups.showProgressPopup(&fileManagerPopupText[text_index][0]);
                    mtPopups.changePopupProgress(0);

                    display.processDisplayUpdateImmediate();
                }
            }
            else // przetwarzaj popup - progress
            {
                if (screenRefreshTimer > 50)
                {
                    screenRefreshTimer = 0;

                    processFileManagerPopupProgress(managerStatus);
                }
            }
        }
        else // zniknij popup
        {
            if (fileManagerPopupState > 0)
            {
                mtPopups.hideProgressPopup();
                fileManagerPopupState = 0;
                fileManagerLastProgress = 0;
                noProgressChangeCounter = 0;
            }
        }
    }
}

void Interface::processFileManagerPopupProgress(uint8_t status)
{

    int8_t progress = -1;

    switch (status)
    {
        case fmBrowsingSamples: break;
        case fmImportingSamplesToWorkspace: progress = newFileManager.getProgress(); break;
        case fmCopyingInstrumentsInWorkspace: break;
        case fmDeleteingInstruments: break;
        case fmPreviewSampleFromSd: break;
        case fmLoadingProjectfromWorkspace: break;
        case fmLoadingProjectFromProjects: progress = newFileManager.getProgress(); break;
        case fmSavingProjectToWorkspace: break;
        case fmSavingProjectToProjects: progress = newFileManager.getProgress(); break;
        case fmLoadingPatternFromWorkspace: break;
        case fmExportingSoundSong:
        case fmExportingSoundSongStems:
        case fmExportingSoundPattern:
        case fmExportingSoundPatternStems:
        case fmExportingSoundRenderSelection:
            progress = clamp<int>(exporter.getProgress(), 0, 100);
            break;
        case fmExportingProjectSamples: progress = newFileManager.getProgress(); break;
        case fmSavingRecordedSound: progress = newFileManager.getProgress(); break;
        case fmSavingImportingRecordedSound: progress = newFileManager.getProgress(); break;
        case fmImportingSampleFromSampleEditor: break;
        case fmImportingMod: progress = newFileManager.importMod_getProgress(); break;
        case fmExportingMod: progress = newFileManager.exportItFile_getProgress(); break;
        default: break;
    }

    // pchanie progressu kiedy nie zmienia sie przez dluzszy czas
    if (fileManagerLastProgress == progress && fileManagerLastProgress < 100)
    {
        noProgressChangeCounter++;

        if (noProgressChangeCounter > 5)
        {
            progress = fileManagerLastProgress + 1;
        }
    }

    if (progress >= 0 && fileManagerLastProgress < progress)
    {
        noProgressChangeCounter = 0;
        fileManagerLastProgress = progress;
        mtPopups.changePopupProgress(progress);
    }
}

void Interface::changeMasterVolume(int value)
{
    changeVolume(value);
    mtPopups.showMasterVolumePopup();
}
