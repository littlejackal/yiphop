#ifndef LIBS_NEWDISPLAY_SIMPLEBOX_H_
#define LIBS_NEWDISPLAY_SIMPLEBOX_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class SimpleBox : public cDisplayControl
{
  public:
    SimpleBox(strControlProperties* properties = NULL);
    virtual ~SimpleBox();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    uint16_t textStyle;
    int16_t textFont;
};

#endif /* LIBS_NEWDISPLAY_SIMPLEBOX_H_ */
