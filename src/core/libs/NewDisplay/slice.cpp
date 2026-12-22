#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "sliceControl.h"

cSlicePoints::cSlicePoints(strControlProperties* properties)
  : cDisplayControl(controlIdSlicePoints, 1)
{
    colorsCount = 3;
    colors = display.getTheme().sliceColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        points = NULL;
        value = 0;
        width = 0;
        height = 0;
        style = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    points = (strSlicePoints*)properties->data;

    posX = properties->x;
    posY = properties->y;

    text = properties->text;
    value = properties->value;

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cSlicePoints::~cSlicePoints()
{
}

//--------------------------------------------------------------------------------
void cSlicePoints::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cSlicePoints::setText(const char* text)
{
    this->text = text;
}

void cSlicePoints::setValue(int value)
{
}

void cSlicePoints::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cSlicePoints::setData(void* data)
{
    points = (strSlicePoints*)data;
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cSlicePoints::draw(Canvas& canvas)
{
    if (points == NULL)
    {
        return;
    }

    canvas.setLineWidth(16);

    uint16_t start = 0;
    const int selectedDiff = 9;

    for (uint8_t i = 0; i < points->sliceCount; i++)
    {
        if (points->slice[i] >= 0)
        {
            start = points->slice[i] + posX;
            bool selected = false;

            if (points->selected == i)
            {
                selected = true;
                canvas.setColor(points->isSliceZerocrossed[i] ? colors[2] : colors[1]);
            }
            else
            {
                canvas.setColor(colors[0]);
            }

            const int lift = selected ? selectedDiff : 0;

            // point
            canvas.line(start, posY - (1 + lift), start, posY + height);

            // marker
            canvas.line(start - 4, posY - (7 + lift), start + 4, posY - (7 + lift));
            canvas.line(start + 4, posY - (7 + lift), start, posY - (2 + lift));
            canvas.line(start, posY - (2 + lift), start - 4, posY - (7 + lift));
        }
    }
}
