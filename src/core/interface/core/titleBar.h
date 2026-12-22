#ifndef INTERFACE_CORE_TITLEBAR_H_
#define INTERFACE_CORE_TITLEBAR_H_

#include <inttypes.h>
#include "commonControls.h"
#include "displayStructs.h"

class Interface;
class Synth;

class TitleBar
{
  public:
    TitleBar()
      : visible(false),
        titleLabel(-1),
        rightLabel(-1),
        bar(-1),
        performBox(-1),
        boxLastColor(0),
        boxShowLoopCount(0)
    {
    }
  private:
  public:
    void init(Synth* synth);
    void initControls();
    void refreshColors();

    void show(bool showRightLabel = false);
    void hide();

    void setTitle(const char* text);
    void setRightLabel(const char* text);
    void showCurrentInstrumentOnRightLabel();

    void showRightLabel(bool show);

    void refresh();

    friend class Interface;

  private:
    static const int kPerformance1Treshold = 85;
    static const int kPerformance2Treshold = 93;
    static const int kPerformance3Treshold = 99;
    static const int kBoxHideDelayLoopCount = 3;

    bool visible;

    hControl titleLabel;
    hControl rightLabel;
    hControl bar;
    hControl performBox;

    strLabelData barLabelData;

    char timerText[50];

    Synth* synth;

    uint32_t boxLastColor;
    uint8_t boxShowLoopCount;
};

extern TitleBar titleBar;

#endif /* INTERFACE_CORE_TITLEBAR_H_ */
