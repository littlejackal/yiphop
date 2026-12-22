#ifndef LIBS_BAR_CONTROL_H_
#define LIBS_BAR_CONTROL_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

struct strBarData
{
    strBarData() : changingColor(0), value(0xFFFFFF) {}
    explicit strBarData(uint8_t changing) : changingColor(changing), value(0xFFFFFF) {}

    uint8_t changingColor;
    int value;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cBar : public cDisplayControl
{
  public:
    cBar(strControlProperties* properties = NULL);
    virtual ~cBar();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    strBarData* data;

    uint16_t textStyle;
    int16_t textFont;
};

#endif
