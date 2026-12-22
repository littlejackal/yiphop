#ifndef LIBS_NEWDISPLAY_NOTESKEYBOARD_H_
#define LIBS_NEWDISPLAY_NOTESKEYBOARD_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

struct strcNotesKeyboardData
{
    strcNotesKeyboardData() : editButtonsVisible(false) {}

    char** labels;
    bool editButtonsVisible;
};

class cNotesKeyboard : public cDisplayControl
{
  public:
    cNotesKeyboard(strControlProperties* properties = NULL);
    virtual ~cNotesKeyboard();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

  private:
    uint16_t textStyle;
    int16_t textFont;
    strcNotesKeyboardData* data;
};

#endif
