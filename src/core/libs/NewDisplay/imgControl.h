#ifndef LIBS_NEWDISPLAY_IMGCONTROL_H_
#define LIBS_NEWDISPLAY_IMGCONTROL_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cImg : public cDisplayControl
{
  public:
    cImg(strControlProperties* properties = NULL);
    virtual ~cImg();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    uint16_t textStyle;
    int16_t textFont;
    const uint8_t* ringHeadRow;
};

#endif
