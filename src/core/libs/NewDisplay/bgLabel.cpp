#include <inttypes.h>
#include "FT812.h"

#include "commonControls.h"
#include "display.h"
#include "displayControls.h"

#include <string.h>
#include "canvasText.h"

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
cBgLabel::cBgLabel(strControlProperties* properties)
  : cDisplayControl(controlIdBgLabel, 1)
{
    colorsCount = 3;
    colors = display.getTheme().bottomButtonsBgColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        data = NULL;
        width = 0;
        height = 0;
        style = 0;
        value = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    posX = properties->x;
    posY = properties->y;

    text = properties->text;

    value = properties->value;

    data = (strBgLabelData*)(properties->data);

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cBgLabel::~cBgLabel()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cBgLabel::setStyle(uint32_t style)
{
    this->style = style;
}

void cBgLabel::setText(const char* text)
{
    this->text = text;
}

void cBgLabel::setValue(int value)
{
    this->value = value;
}

void cBgLabel::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cBgLabel::setData(void* data)
{
    this->data = (strBgLabelData*)(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cBgLabel::draw(Canvas& canvas)
{
    int16_t border_x = posX;
    int16_t border_y = posY;

    if (style & controlStyleCenterX)
    {
        border_x = posX - (width / 2);
    }
    if (style & controlStyleCenterY)
    {
        border_y = posY - (height / 2);
    }

    //------------------------------------------

    // background (the Tracker left the line width to whatever was drawn
    // before; 1 px as on most screens)
    canvas.setColor(colors[1]);
    canvas.setLineWidth(16);
    canvas.rect(border_x + 1, border_y, border_x + width - 2, border_y + height);

    canvas.setColor(colors[0]);
    canvas.setLineWidth(8);

    for (uint8_t i = 1; i < 8; i++)
    {
        if (value & (1 << i))
        {
            canvas.line((width / 8) * i + posX, posY + height / 4,
                        (width / 8) * i + posX, posY + height);
        }
    }

    //------------------------------------------

    if (style & controlStyleBorder)
    {
        canvas.setColor(colors[2]);
        canvas.setLineWidth(24);
        drawOutline(canvas, border_x, border_y, border_x + width, border_y + height);
    }

    canvas.setLineWidth(16);
}
