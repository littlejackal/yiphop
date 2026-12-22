#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "commonControls.h"
#include "display.h"

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
cFrame::cFrame(strControlProperties* properties)
  : cDisplayControl(controlIdFrame, 1)
{
    colorsCount = 2;
    colors = display.getTheme().frameColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        data = NULL;
        width = 0;
        height = 0;
        style = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    posX = properties->x;
    posY = properties->y;

    text = properties->text;
    data = (strFrameData*)properties->data;

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cFrame::~cFrame()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cFrame::setStyle(uint32_t style)
{
    this->style = style;
}

void cFrame::setText(const char* text)
{
    this->text = text;
}

void cFrame::setValue(int value)
{
    this->value = value;
}

void cFrame::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cFrame::setData(void* data)
{
    this->data = (strFrameData*)data;
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cFrame::draw(Canvas& canvas)
{
    if (data == NULL)
    {
        return;
    }

    if (data->placesCount == 0)
    {
        return;
    }

    if (value >= data->placesCount)
    {
        value = data->placesCount - 1;
    }
    else if (value < 0)
    {
        value = 0;
    }

    uint8_t loopCount = 0;
    uint8_t foundActive = 0;

    if (data->multiSelActiveNum == 0)
    {
        loopCount = 1;
    }
    else
    {
        loopCount = 8;
    }

    for (uint8_t i = 0; i < loopCount; i++)
    {
        if ((data->multisel[i].isActive) || (i == 0 && data->multiSelActiveNum == 0))
        {
            if ((foundActive == data->multiSelActiveNum) && (data->multiSelActiveNum != 0))
            {
                break;
            }

            foundActive++;
            uint8_t source;

            if (data->multiSelActiveNum)
            {
                source = data->multisel[i].frameNum;
            }
            else
            {
                source = value;
            }

            if (source >= data->placesCount || data->places[source] == NULL)
            {
                continue;
            }
            int16_t border_x = *(data->places[source]);
            int16_t border_y = *((data->places[source]) + 1);
            int16_t border_w = *((data->places[source]) + 2);
            int16_t border_h = *((data->places[source]) + 3);

            if (style & controlStyleCenterX)
            {
                border_x = posX - (width / 2);
            }

            if (style & controlStyleBackground)
            {
                if (style & controlStyleRoundedBorder)
                {
                    canvas.setLineWidth(32);
                }
                else
                {
                    canvas.setLineWidth(16);
                }

                canvas.setColor(colors[1]);

                canvas.rect(border_x, border_y, border_x + border_w, border_y + border_h);
            }

            canvas.setColor(colors[0]);

            canvas.setLineWidth(kRedFrameWidth);
            const int16_t x1 = border_x + border_w, y1 = border_y + border_h;
            canvas.line(border_x, border_y, x1, border_y);
            canvas.line(x1, border_y, x1, y1);
            canvas.line(x1, y1, border_x, y1);
            canvas.line(border_x, y1, border_x, border_y);
        }
    }
}
