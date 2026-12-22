#include <inttypes.h>
#include "titleBar.h"
#include "core/interfaceDefs.h"
#include "display.h"


TitleBar titleBar;

static elapsedMillis refreshTimer;


void TitleBar::init(Synth* synth)
{
    this->synth = synth;
}

void TitleBar::initControls()
{
    strControlProperties prop;
    prop.x = 9;
    prop.y = 13;
    prop.w = 270;
    prop.colors = display.getTheme().topBarLabelColors;
    prop.style = (controlStyleCenterY | controlStyleFont4 | controlStyleLimitTextWidth);
    titleLabel = display.createControl<cLabel>(&prop);

    prop.y = 13;
    prop.x = 790;
    prop.colors = display.getTheme().topBarLabelColors;
    prop.style = (controlStyleRightX | controlStyleCenterY | controlStyleFont4);
    rightLabel = display.createControl<cLabel>(&prop);


    prop.style = 0;
    prop.colors = &display.getTheme().red;
    prop.x = 297;
    prop.y = 0;
    prop.w = 170;
    prop.h = 1;
    prop.value = 0;
    performBox = display.createControl<SimpleBox>(&prop);

    barLabelData.line.color = display.getTheme().topBarLabelColors[2];
    barLabelData.line.x1 = 0;
    barLabelData.line.x2 = 800;
    barLabelData.line.y1 = 28;
    barLabelData.line.y2 = 28;

    prop.style = (controlStyleBackground | controlStyleSpecialFx);
    prop.colors = display.getTheme().topBarLabelColors;
    prop.x = 0;
    prop.y = 0;
    prop.w = 800;
    prop.h = 28;
    prop.value = 0;
    prop.data = &barLabelData;
    bar = display.createControl<cLabel>(&prop);
}

void TitleBar::refreshColors()
{
    display.setControlColors(titleLabel, display.getTheme().topBarLabelColors);
    display.setControlColors(rightLabel, display.getTheme().topBarLabelColors);
    display.setControlColors(performBox, &display.getTheme().red);
    barLabelData.line.color = display.getTheme().topBarLabelColors[2];
    display.setControlColors(bar, display.getTheme().topBarLabelColors);
}

void TitleBar::show(bool showRightLabel)
{
    display.setControlShow(titleLabel);
    display.refreshControl(titleLabel);

    if (showRightLabel)
    {
        display.setControlShow(rightLabel);
        display.refreshControl(rightLabel);
    }
    else
    {
        display.setControlHide(rightLabel);
    }


    display.setControlShow(bar);
    display.refreshControl(bar);

    visible = true;
}

void TitleBar::setTitle(const char* text)
{
    display.setControlText(titleLabel, text);
    display.refreshControl(titleLabel);
}

void TitleBar::setRightLabel(const char* text)
{
    display.setControlText(rightLabel, text);
    display.refreshControl(rightLabel);
}

void TitleBar::showCurrentInstrumentOnRightLabel()
{
    static char actualInstrName[SAMPLE_NAME_SIZE + 1];
    actualInstrName[0] = 0;

    uint8_t idx = mtProject.values.lastUsedInstrument;

    if (idx >= SYNTH_INSTRUMENTS_START_IDX)
    {
    }
    else if (idx >= MIDI_INSTRUMENTS_START_IDX)
    {
        snprintf(actualInstrName,
                 SAMPLE_NAME_SIZE,
                 "%d. MIDI Channel %d",
                 idx + 3,
                 (idx - MIDI_INSTRUMENTS_START_IDX) + 1);
    }
    else
    {
#ifdef SHOW_EMPTY_SLOT_LABEL
        if (mtProject.instrument[idx].isActive)
        {
#endif
            snprintf(actualInstrName,
                     SAMPLE_NAME_SIZE,
                     "%d. %s",
                     idx + 1,
                     mtProject.instrument[idx].sample.file_name);
#ifdef SHOW_EMPTY_SLOT_LABEL
        }
        else
        {
            snprintf(actualInstrName, SAMPLE_NAME_SIZE, "%d. Empty slot", idx + 1);
        }
#endif
    }

    display.setControlText(rightLabel, actualInstrName);
    display.setControlShow(rightLabel);
    display.refreshControl(rightLabel);
}

void TitleBar::showRightLabel(bool show)
{
    if (show)
    {
        display.setControlShow(rightLabel);
    }
    else
    {
        display.setControlHide(rightLabel);
    }
    display.refreshControl(rightLabel);
}

void TitleBar::hide()
{
    display.setControlHide(titleLabel);
    // display.refreshControl(titleLabel);

    display.setControlHide(rightLabel);
    // display.refreshControl(rightLabel);


    display.setControlHide(bar);
    display.refreshControl(bar);

    visible = false;
}

void TitleBar::refresh()
{
    if (refreshTimer < 300)
    {
        return;
    }

    refreshTimer = 0;


}
