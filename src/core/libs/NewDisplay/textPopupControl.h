#ifndef LIBS_NEWDISPLAY_TEXTPOPUPCONTROL_H_
#define LIBS_NEWDISPLAY_TEXTPOPUPCONTROL_H_

#include <stddef.h>
#include <inttypes.h>
struct strTextPopupData
{
    strTextPopupData()
      : textLinesCount(1),
        multiLineColors(NULL),
        multiLineStyle(NULL),
        multiLineText(NULL)
    {
    }

    uint8_t textLinesCount;

    uint32_t** multiLineColors;
    uint32_t** multiLineStyle;
    char** multiLineText;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cTextPopup : public cDisplayControl
{
  public:
    cTextPopup(strControlProperties* properties = NULL);
    virtual ~cTextPopup();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    uint16_t textStyle;

    strTextPopupData* data;
};

#endif
