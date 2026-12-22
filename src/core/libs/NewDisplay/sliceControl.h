#ifndef SLICE_CONTROL_H_
#define SLICE_CONTROL_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"
#include "mtStructs.h"

struct strSlicePoints
{
    strSlicePoints() : sliceCount(0), slice(), selected(0) {}

    uint8_t sliceCount;
    int16_t slice[MAX_SLICE_NUMBER];
    bool isSliceZerocrossed[MAX_SLICE_NUMBER];
    uint8_t selected;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cSlicePoints : public cDisplayControl
{
  public:
    cSlicePoints(strControlProperties* properties = NULL);
    virtual ~cSlicePoints();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    strSlicePoints* points;

    uint16_t textStyle;
    int16_t textFont;
};

#endif
