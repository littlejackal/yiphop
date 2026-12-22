#ifndef LIBS_NEWDISPLAY_BOXMENUCONTROL_H_
#define LIBS_NEWDISPLAY_BOXMENUCONTROL_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

struct strBoxMenuData
{
    uint8_t columnsCount;
    uint8_t rowsCount;

    char** textList;

    struct Modes
    {
        uint8_t count;
        uint8_t current;
    };

    Modes** modes;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cBoxMenu : public cDisplayControl
{
  public:
    cBoxMenu(strControlProperties* properties = NULL);
    virtual ~cBoxMenu();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

  protected:
    strBoxMenuData* data;

    uint16_t textStyle;
};

#endif
