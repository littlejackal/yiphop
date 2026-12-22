#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "barControl.h"
#include "display.h"
#include "displayControls.h"
#include "canvasText.h"

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
cBar::cBar(strControlProperties* properties)
  : cDisplayControl(controlIdBar, 1)
{
    colorsCount = 5;
    colors = display.getTheme().activeBarColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        data = NULL;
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

    data = (strBarData*)(properties->data);

    setStyle(properties->style);
}

cBar::~cBar()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cBar::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t fontIdx = FONT_INDEX_FROM_STYLE;
    fontIdx = (fontIdx >= 0) ? fontIdx : 0;
    font = &fonts[fontIdx];
    textFont = font->handle;
}

void cBar::setText(const char* text)
{
    this->text = text;
}

void cBar::setValue(int value)
{
    this->value = value;
}

void cBar::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cBar::setData(void* data)
{
    data = (strBarData*)(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cBar::draw(Canvas& canvas)
{
    uint16_t barWidth = /*(width >= 800/8) ? 800/8-20 : */ width - 20;
    uint16_t barX = posX + (width - barWidth) / 2; //(width > 800/8) ? posX+5 : posX + width/2;
    uint16_t barY = posY + 10;
    uint16_t barHeight = height - 25;

    if (style & controlStyleBackground)
    {
        canvas.setColor(colors[4]);
        canvas.setLineWidth(16);
        canvas.rect(posX, posY, posX + width, posY + height);

        if (style & controlStyleBottomShadow)
        {
            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);

            canvas.save();
            uint16_t grad_y = posY + height - 10;
            uint16_t grad_h = 12;
            canvas.setClip(posX, grad_y, width + 1, grad_h);
            canvas.gradient(0, grad_y, colors[4], 0, grad_y + grad_h, 0x0);
            canvas.restore();

            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
        }
    }

    if (style & controlStyleValue_0_100 && value < 0)
    {
    }
    else // jesli ma pokazywac jakas wartosc to rysowac
    {
        // kontener
        canvas.setColor(colors[3]);
        canvas.setLineWidth(16);
        canvas.rect(posX + 10, posY + 11, posX + width - 10, posY + height - 14);

        if (style & controlStyleGradient)
        {
            canvas.save();
            canvas.setClip(posX + 10, posY + 11, 8, height - 25);
            canvas.gradient(posX + 10, 0, 0x0, posX + 18, 0, colors[3]);
            canvas.restore();
        }
    }

    if (style & controlStyleVerticalText)
    {
        if (text != NULL && text[0] != '\0')
        {
            const strFont* drawFont = (font != NULL) ? font : &fonts[1];
            const uint16_t side = 2u * (drawFont->height / 2u);
            const int16_t maxTextPx =
              (barHeight > 24) ? static_cast<int16_t>(barHeight - 24) : static_cast<int16_t>(barHeight);

            int16_t totalPx = 0;
            uint8_t drawLen = 0;
            for (uint8_t i = 0; text[i] != '\0'; i++)
            {
                uint8_t ch = static_cast<uint8_t>(text[i]);
                int16_t adv = (ch < 148) ? (drawFont->data[ch] + 1) : (drawFont->height / 2);
                if (totalPx + adv > maxTextPx)
                {
                    break;
                }
                totalPx += adv;
                drawLen++;
            }

            if (drawLen > 0)
            {
                canvas.setColor(colors[0]);

                int16_t x = posX + (width / 2) - (drawFont->height / 2);
                int16_t y = barY + (barHeight / 2) + (totalPx / 2) - side;

                drawVerticalText(canvas, x, y, drawFont->handle, drawFont->data,
                                 drawFont->height, text, drawLen);
            }
        }
        return;
    }

    if (style & controlStyleCompareTwoValues && value >= 0 && value <= 100 && data->value >= 0 &&
        data->value <= 100)
    {
        uint16_t barFillY = barHeight - (barHeight * value) / 100;
        int8_t valueSub = data->value - value;
        int8_t absValueSub = (valueSub >= 0) ? valueSub : -valueSub;
        uint16_t compareBarHeight = (barHeight * absValueSub) / 100;

        canvas.setColor(colors[0]);

        canvas.setLineWidth(16);
        canvas.rect(barX + 1,
                    (valueSub < 0) ? barY + barFillY + compareBarHeight : barY + barFillY,
                    barX + barWidth - 1, barY + barHeight);

        if (valueSub > 0)
        {
            canvas.setColor(colors[1]);
            canvas.rect(barX, barY + barFillY, barX + barWidth - 1,
                        barY + barFillY - compareBarHeight);
        }
        else if (valueSub < 0)
        {
            canvas.setColor(colors[2]);
            canvas.rect(barX + barWidth - 1, barY + barFillY + compareBarHeight, barX + 1,
                        barY + barFillY);
        }
    }
    if (style & controlStyleValue_0_100 && value >= 1000 && value < 1256)
    {
        uint8_t wtBend = (uint8_t)(value - 1000);
        uint8_t nx = (wtBend >> 4) & 0x0F;
        int vx = (nx <= 7) ? (int)nx : ((nx >= 9) ? (int)nx - 16 : 0);
        uint8_t ny = wtBend & 0x0F;
        int vy = (ny <= 7) ? (int)ny : ((ny >= 9) ? (int)ny - 16 : 0);

        int valX = (vx * 100) / 7;
        int valY = (vy * 100) / 7;

        uint16_t subWidth = (barWidth - 5) / 2;
        uint16_t leftX = barX;
        uint16_t rightX = barX + barWidth - subWidth;

        canvas.setColor(colors[4]);
        canvas.setLineWidth(16);
        canvas.rect(leftX + subWidth, posY + 11, rightX - 1, posY + height - 14);

        if (style & controlStyleGradient)
        {
            canvas.save();
            canvas.setClip(rightX, posY + 11, 8, height - 25);
            canvas.gradient(rightX, 0, 0x0, rightX + 8, 0, colors[3]);
            canvas.restore();
        }

        uint16_t halfFill = barHeight / 2;
        uint16_t topX = (barY + 1) + (valX > 0 ? ((halfFill * (100 - valX)) / 100) : halfFill);
        uint16_t botX = barY + barHeight - (valX < 0 ? ((halfFill * (100 + valX)) / 100) : halfFill);

        uint16_t topY = (barY + 1) + (valY > 0 ? ((halfFill * (100 - valY)) / 100) : halfFill);
        uint16_t botY = barY + barHeight - (valY < 0 ? ((halfFill * (100 + valY)) / 100) : halfFill);

        canvas.setColor(colors[0]);
        canvas.setLineWidth(16);
        canvas.rect(leftX + 1, topX, leftX + subWidth - 1, botX);
        canvas.rect(rightX + 1, topY, rightX + subWidth - 1, botY);
    }
    else if (style & controlStyleValue_0_100 && value >= 0 && value <= 100)
    {
        uint16_t barFillY = barHeight - (barHeight * value) / 100;

        if (data != NULL && data->changingColor)
            canvas.setColor(data->value);
        else
            canvas.setColor(colors[0]);

        canvas.setLineWidth(16);
        canvas.rect(barX + 1, barY + barFillY, barX + barWidth - 1, barY + barHeight);
    }
    else if (style & controlStyleReverse_0_100 && value >= 0 && value <= 100)
    {
        uint16_t barFillY = (barHeight * value) / 100;

        if (data != NULL && data->changingColor)
            canvas.setColor(data->value);
        else
            canvas.setColor(colors[0]);

        canvas.setLineWidth(16);
        canvas.rect(barX + 1, barY + barFillY, barX + barWidth - 1, barY);
    }
    else if (style & controlStyleValueLeftRight_100_100 && value >= -100 && value <= 100)
    {

        uint16_t halfFill = barHeight / 2;

        uint16_t barFillYtop =
          (barY + 1) + (value > 0 ? ((halfFill * (100 - value)) / 100) : halfFill);
        uint16_t barFillYbott =
          (barY) + barHeight - (value < 0 ? ((halfFill * (100 + value)) / 100) : halfFill);

        canvas.setColor(colors[0]);

        canvas.setLineWidth(16);
        canvas.rect(barX + 1, barFillYtop, barX + barWidth - 1, barFillYbott);
    }
    else if (style & controlStyleValueLeftRight_24_24 && value >= -24 && value <= 24)
    {
        uint16_t barFillY = barHeight - (barHeight * value) / 100;

        canvas.setColor(colors[0]);

        canvas.setLineWidth(16);
        canvas.rect(barX + 1, barY + barFillY + 1, barX + barWidth - 1, barY + barHeight - 1);
    }
}
