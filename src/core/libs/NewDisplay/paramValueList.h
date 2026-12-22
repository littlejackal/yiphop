#ifndef LIBS_PARAMVALUE_LIST_H_
#define LIBS_PARAMVALUE_LIST_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

#define LIST_LENGTH_MAX    50
#define BITMAP_ICON_OFFSET 5

struct strParamValueList
{
    uint8_t valueEditActive;
    int16_t start;
    uint16_t length;
    uint16_t linesCount;

    char** params;
    char** values;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cParamValueList : public cDisplayControl
{
  public:
    cParamValueList(strControlProperties* properties = NULL);
    virtual ~cParamValueList();

    virtual bool drawsDirectly() const { return true; }
    virtual void advance();
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    uint16_t textStyle;
    const strFont* font;

    strParamValueList* list;

    int16_t listPosition;

    uint16_t barPos;
    uint16_t textListPos;

    uint8_t disableBar;

    int8_t listAnimationStep;

  private:
    void drawRow(Canvas& canvas, int16_t rowIdx, int16_t x, int16_t xEnd, int16_t y);

    // Set by advance() for draw(): -1 when the list is still, else the
    // scroll mode (0: bar moves, 1: text moves) and direction.
    int8_t animMode;
    int8_t animDir;
};

#endif /*LIBS_PARAMVALUE_LIST_H_*/
