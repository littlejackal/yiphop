#ifndef LIBS_NEWDISPLAY_TEXTBOXCONTROL_H_
#define LIBS_NEWDISPLAY_TEXTBOXCONTROL_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

struct strTextBoxData
{
    strTextBoxData() : text() {}

    char* text;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cTextBox : public cDisplayControl
{
  public:
    cTextBox(strControlProperties* properties = NULL);
    virtual ~cTextBox();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    int16_t getNextLineLength();

  protected:
    strTextBoxData* data;
    uint16_t textStyle;
    uint32_t textLength;
    const char* position;
};

#endif
