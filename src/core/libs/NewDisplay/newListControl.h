#ifndef LIBS_NEWDISPLAY_NEWLISTCONTROL_H_
#define LIBS_NEWDISPLAY_NEWLISTCONTROL_H_

#include <stddef.h>
#include <inttypes.h>
#include "displayControls.h"

struct strNewListData
{
    strNewListData()
      : rowHeight(0),
        selectionActive(false),
        params(NULL),
        values(NULL),
        styles(NULL),
        imageIds(NULL),
        selectTab(NULL),
        scrollText(false),
        lineTextLenMax(0)
    {
    }

    uint16_t rowHeight; // 0 = default = 27
    uint16_t length;
    uint16_t linesCount;
    int16_t start;

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct Style
    {
        enum type
        {
            kNoStyle = 0,
            kHeadline
        };

        Style() : value_(0) {}
        Style(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        int value_;
    };

    bool selectionActive;

    char** params;
    char** values;
    Style* styles;
    const int* imageIds;
    uint8_t* selectTab;

    bool scrollText;
    uint16_t lineTextLenMax;
};

// The list of the instrument editor's synth screens in Tracker CE (the
// model list and the parameter list, gInstrEdit.cpp). yiphop removed the
// synth engine (docs/UPSTREAM.md), so the instrument editor creates two
// of these and only ever hides them. Kept for a synth engine or another
// user later.
// Not ported to draw(Canvas&) (M4): it still builds an FT812 display list
// through update(). Port it, and compare it with the list path, when it
// is shown again.
class NewList : public cDisplayControl
{
  public:
    NewList(strControlProperties* properties = NULL);
    virtual ~NewList();

    virtual void update();

    virtual void setStyle(uint32_t style);
    virtual void setText(const char* text);
    virtual void setValue(int value);
    virtual void setColors(const uint32_t* colors);
    virtual void setData(void* data);

  protected:
    int textStyle;

    strNewListData* data;

    int listPosition;
    int barPos;
    int listPos;
    bool disableBar;

    uint32_t textScrollTimeStart;
    uint8_t textScrollItem;
    uint8_t textScrollStage;

    void drawBar(int x1, int y1, int x2, int y2);
    void drawScrollBar();
    void drawTextList(int x1, int x2, int y, int rowH, const strFont* font1, const strFont* font2);
    void drawImagesList(int x1, int x2, int y, int rowH);

    bool listHasHeadlineStyle();
    inline void setRowTextColor(uint32_t* lastColor, int row);
    void getRowParamTextStyle(int dataIdx, int* paramX, int* paramY, const strFont* paramFont);
    void getRowParamTextScroll(int textSpace, int* paramX, const strFont* font, const char* text);
};

#endif /* LIBS_NEWDISPLAY_NEWLISTCONTROL_H_ */
