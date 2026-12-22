#ifndef LIBS_NEWDISPLAY_COMMONCONTROLS_H_
#define LIBS_NEWDISPLAY_COMMONCONTROLS_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

const uint8_t labelBitmapsCount = 2;

struct strLabelData
{
    struct bitmap
    {
        bitmap() : bitmapIndex(0) {}

        uint16_t xValue;
        uint16_t yValue;
        uint8_t bitmapIndex;
    } bitmaps[labelBitmapsCount];

    uint16_t styleValue;

    struct line
    {
        uint16_t x1;
        uint16_t y1;
        uint16_t x2;
        uint16_t y2;
        uint32_t color;
    } line;

    struct DotIndicator
    {
        uint8_t count;
        uint8_t current;
    } dotIndicator;
};

typedef struct
{
    uint8_t isActive;
    uint8_t frameNum;

} multisel_control_t;

struct strEditData
{
    uint8_t isFrame;
    uint8_t selectionStart;
    uint8_t selectionWidth;
};

struct strFrameData
{
    uint8_t startPlace;
    uint16_t placesCount;
    const uint16_t* places[12];

    uint8_t multiSelActiveNum;
    multisel_control_t multisel[8];
};

struct strBgLabelData
{
    strBgLabelData() : activDivLine(255) {}

    uint8_t activDivLine;
};

//--------------------------------------------------------------------
class cLabel : public cDisplayControl
{
  public:
    cLabel(strControlProperties* properties = NULL);
    virtual ~cLabel();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    void setText2(const char* text);
    void setStyle2(uint32_t style);

  protected:
    uint16_t textStyle1;
    uint16_t textStyle2;
    strLabelData* data;
    const strFont* font2;
    const char* text2;
    uint32_t style2;

    void drawTextUnderline(Canvas& canvas,
                           const char* text,
                           const strFont* textFont,
                           uint16_t textX,
                           uint16_t textY,
                           uint16_t textStyle);
};

//--------------------------------------------------------------------
class cEdit : public cDisplayControl
{
  public:
    cEdit(strControlProperties* properties = NULL);
    virtual ~cEdit();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    uint16_t textStyle;

  private:
    strEditData* data;
};

//--------------------------------------------------------------------
class cFrame : public cDisplayControl
{
  public:
    cFrame(strControlProperties* properties = NULL);
    virtual ~cFrame();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    strFrameData* data;
};

//--------------------------------------------------------------------
class cBgLabel : public cDisplayControl
{
  public:
    cBgLabel(strControlProperties* properties = NULL);
    virtual ~cBgLabel();

    virtual bool drawsDirectly() const { return true; }
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);
    void string2Bitmaps(int16_t x, int16_t y, char* string, int8_t length);

    strBgLabelData* data;
};

//--------------------------------------------------------------------

#endif
