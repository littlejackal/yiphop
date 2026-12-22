#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "progressCursorControl.h"

cProgressCursor::cProgressCursor(strControlProperties* properties)
  : cDisplayControl(controlIdProgressCursor, 1)
{
    colorsCount = 2;
    colors = display.getTheme().waveformProgressColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        width = 0;
        height = 0;

        this->style = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    posX = properties->x;
    posY = properties->y;
    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cProgressCursor::~cProgressCursor()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cProgressCursor::setStyle(uint32_t style)
{
    this->style = style;
}

void cProgressCursor::setText(const char* text)
{
}

void cProgressCursor::setValue(int value)
{
    this->value = value;
}

void cProgressCursor::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cProgressCursor::setData(void* data)
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cProgressCursor::draw(Canvas& canvas)
{
    if (value > 0 && value < width)
    {
        canvas.setColor(colors[1]);
        canvas.line(posX + value, posY, posX + value, posY + height);
    }
}
