#ifndef LIBS_NEWDISPLAY_LIST_H_
#define LIBS_NEWDISPLAY_LIST_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

#define LIST_LENGTH_MAX    50
#define BITMAP_ICON_OFFSET 5

typedef struct special_icon_t
{
    special_icon_t() : useSpecialIcons(0) {}

    uint8_t useSpecialIcons;
    int8_t iconPositionInList;
    uint8_t iconNum;

} special_icon_t;

struct strList
{
    strList() : lineWidthMax(0), lineTextLenMax(0) {}

    int16_t start;
    uint16_t length;
    uint16_t linesCount;

    uint8_t* selectTab;
    uint8_t selectionActive;

    special_icon_t icon;

    uint16_t lineWidthMax;
    uint16_t lineTextLenMax;

    char** data;
};

//--------------------------------------------------------------------
//--------------------------------------------------------------------
//--------------------------------------------------------------------
class cList : public cDisplayControl
{
  public:
    cList(strControlProperties* properties = NULL);
    virtual ~cList();

    virtual bool drawsDirectly() const { return true; }
    virtual void advance();
    virtual void draw(Canvas& canvas);

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

    uint16_t textStyle;

    strList* list;

    int16_t listPosition;

    uint16_t barPos;
    uint16_t textListPos;

    uint8_t disableBar;

    int8_t listAnimationStep;

    uint32_t textScrollTime;
    uint32_t textScrollTimeStart;
    uint16_t textScrollItem;

  private:
    void setRowColor(Canvas& canvas, uint16_t rowIdx);

    // Set by advance() for draw(): -1 when the list is still, else the
    // scroll mode (0: bar moves, 1: text moves) and direction.
    int8_t animMode;
    int8_t animDir;
};

#endif
