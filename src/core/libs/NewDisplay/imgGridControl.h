#ifndef LIBS_NEWDISPLAY_IMGGRIDCONTROL_H_
#define LIBS_NEWDISPLAY_IMGGRIDCONTROL_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

struct strImgGridData
{
    strImgGridData() : imgW(0), imgH(0), showSelection(false) {}

    uint8_t columnsCount;
    uint8_t rowsCount;

    uint8_t imgW;
    uint8_t imgH;

    bool showSelection;
    int selection;

    char** textList;
    int8_t* imgList;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
// The image grid of the instrument editor's synth screens in Tracker CE
// (gInstrEdit.cpp). yiphop removed the synth engine (docs/UPSTREAM.md),
// so the instrument editor creates one and only ever hides it. Kept for
// a synth engine or another user later.
// Not ported to draw(Canvas&) (M4): it still builds an FT812 display list
// through update(). Port it, and compare it with the list path, when it
// is shown again.
class ImgGrid : public cDisplayControl
{
  public:
    ImgGrid(strControlProperties* properties = NULL);
    virtual ~ImgGrid();

    virtual void update();

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

  protected:
    strImgGridData* data;

    uint16_t textStyle;
};

#endif
