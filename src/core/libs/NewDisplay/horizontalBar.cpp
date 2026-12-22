#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "horizontalBarControl.h"
#include "canvasText.h"

cHorizontalBar::cHorizontalBar(strControlProperties* properties)
  : cDisplayControl(controlIdHorizontalBar, 1)
{
    colorsCount = 4;
    colors = display.getTheme().popupHorizontalBarColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        value = 0;
        width = 0;
        height = 0;
        style = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    posX = properties->x;
    posY = properties->y;

    text = properties->text;
    value = properties->value;

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cHorizontalBar::~cHorizontalBar()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cHorizontalBar::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cHorizontalBar::setText(const char* text)
{
    this->text = text;
}

void cHorizontalBar::setValue(int value)
{
    this->value = value;
}

void cHorizontalBar::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cHorizontalBar::setData(void* data)
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cHorizontalBar::draw(Canvas& canvas)
{
    uint16_t frameWidth = width;
    uint16_t frameX = posX; //(width > 800/8) ? posX+5 : posX + width/2;

    uint16_t frameHeight = height;
    uint16_t frameY = posY;

    uint16_t barWidth = (5 * width) / 7;
    uint16_t barX = posX + (width / 7);

    uint16_t barHeight = 2;
    uint16_t barY = posY + ((3 * height) / 5);

    uint16_t textX = posX + (width / 2);
    uint16_t textY = posY + ((2 * height) / 6);

    if ((style & controlStyleBackground))
    {
        canvas.setColor(colors[0]);
        canvas.setLineWidth(16);
        canvas.rect(frameX + 1, frameY + 1, frameX + frameWidth - 1, frameY + frameHeight - 1);

        // The frame, as the LINE_STRIP of its four corners.
        canvas.setColor(colors[1]);
        canvas.setLineWidth(16);
        canvas.line(frameX, frameY, frameX + frameWidth, frameY);
        canvas.line(frameX + frameWidth, frameY, frameX + frameWidth, frameY + frameHeight);
        canvas.line(frameX + frameWidth, frameY + frameHeight, frameX, frameY + frameHeight);
        canvas.line(frameX, frameY + frameHeight, frameX, frameY);
    }

    if ((style & controlStyleValue_0_100))
    {
        canvas.setLineWidth(16);
        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);

        if (style & controlStyleNoTransparency)
        {
            canvas.setColor(colors[3]);
            canvas.rect(barX, barY, barX + barWidth, barY + barHeight);
        }

        if (value > 0)
        {
            int tempVal = value;
            if (tempVal > 100)
            {
                tempVal = 100;
            }

            uint16_t barFillY = (barWidth * tempVal) / 100;

            canvas.setColor(colors[2]);
            canvas.rect(barX, barY, barX + barFillY, barY + barHeight);
        }

        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);

        // In the last colour set, as before.
        if (text != NULL)
        {
            drawText(canvas, textX, textY, textFont, OPT_CENTER, text);
        }
    }
}
