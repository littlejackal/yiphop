#ifndef LIBS_NEWDISPLAY_MULTILABELCONTROL_H_
#define LIBS_NEWDISPLAY_MULTILABELCONTROL_H_

#include <stddef.h>
#include <inttypes.h>
struct strMultiLabelData
{
    strMultiLabelData()
      : xOffset(0),
        yOffset(0),
        textLinesCount(1),
        selected(0),
        style(),
        text(),
        yForFxTextHole(0)
    {
    }

    uint16_t xOffset;
    uint16_t yOffset;

    uint8_t textLinesCount;

    uint8_t selected;
    uint32_t style[5];
    char* text[5];

    uint16_t yForFxTextHole;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cMultiLabel : public cDisplayControl
{
  public:
    cMultiLabel(strControlProperties* properties = NULL);
    virtual ~cMultiLabel();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    uint16_t textStyle;
    strMultiLabelData* data;
};

#endif
