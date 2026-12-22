
#include <inttypes.h>
#include "FT812.h"

#include "commonControls.h"
#include "display.h"
#include "displayControls.h"

#include <string.h>
#include "canvasText.h"

cLabel::cLabel(strControlProperties* properties)
    : cDisplayControl(controlIdLabel, 1),
      data(NULL),
      text2(NULL),
      style2(0)
{
    colorsCount = 4;
    colors = display.getTheme().defaultTextColors;

    if (properties == NULL)
    {
        data = NULL;
        style2 = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    posX = properties->x;
    posY = properties->y;

    text = properties->text;

    value = properties->value;

    data = (strLabelData*)(properties->data);

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
    setStyle2(properties->style);
}

cLabel::~cLabel()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cLabel::setStyle(uint32_t style)
{
    this->style = style;

    textStyle1 = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                 (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                 (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    font = &fonts[textFont];
}

void cLabel::setStyle2(uint32_t style)
{
    this->style2 = style;

    textStyle2 = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                 (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                 (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    font2 = &fonts[textFont];
}

void cLabel::setText(const char* text)
{
    this->text = text;
}

void cLabel::setText2(const char* text)
{
    this->text2 = text;
}

void cLabel::setValue(int value)
{
    this->value = value;
}

void cLabel::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cLabel::setData(void* data)
{
    this->data = (strLabelData*)(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cLabel::draw(Canvas& canvas)
{
    int16_t border_x = posX; //, border_y = posY-2;
    int16_t border_y = posY;

    int16_t lines_step_y = 0;
    int16_t text_x = posX;
    int16_t text_y = posY + (18 - font->height / 2);
    // int16_t text_h = height;

    if (value > 0 && value < 2 && height > font->height)
    {
        // lines_step_y = (text_h - font->height*(value+1)) / (value+2) + font->height;
        lines_step_y = 20;
    }

    if (style & controlStyleCenterX)
    {
        border_x = posX - (width / 2);
    }
    if (style & controlStyleCenterY)
    {
        // border_y = posY - (height/2);

        if (value == 0)
        {
            text_y = posY + (height / 2);
        }
        else
        {
            text_y = (posY + (height / 2)) - ((lines_step_y / 2) * value);
        }
    }

    if (style & controlStyleBackground)
    {
        if (style & controlStyleNoTransparency)
        {
            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);
        }

        canvas.setColor(colors[1]);

        if (style & controlStyleRoundedBorder)
            canvas.setLineWidth(32);
        else
            canvas.setLineWidth(16);

        canvas.rect(border_x, border_y, border_x + width, border_y + height);

        if (style & controlStyleBottomShadow)
        {
            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);

            canvas.save();
            uint16_t grad_y = border_y + height - 10;
            uint16_t grad_h = 12;
            canvas.setClip(border_x, grad_y, width + 1, grad_h);
            canvas.gradient(0, grad_y, colors[1], 0, grad_y + grad_h, 0x0);
            canvas.restore();

            //			canvas.setColor(colors[0]);
            //			canvas.setLineWidth(1);
            //			API_BEGIN(LINES);
            //			API_VERTEX2F(border_x-1, border_y);
            //			API_VERTEX2F(border_x-1, border_y+height);
            //			API_VERTEX2F(border_x+width+1, border_y);
            //			API_VERTEX2F(border_x+width+1, border_y+height);
            //			API_END();

            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
        }

        if (style & controlStyleNoTransparency)
        {
            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
        }
    }
    if (style & controlStyleBorder)
    {
        canvas.setColor(colors[2]);

        canvas.setLineWidth(8);

        drawOutline(canvas, border_x, border_y, border_x + width, border_y + height);
    }

    if (style & controlStyleVerticalText)
    {
        canvas.setColor(colors[0]);

        int16_t x = posX, y = posY;
        int16_t txtLen = strlen(text);

        if (style & controlStyleCenterX)
        {
            x -= font->height / 2;
        }
        if (style & controlStyleCenterY)
        {
        }

        drawVerticalText(canvas, x, y, font->handle, font->data, font->height, text, txtLen);
    }
    /*
     else if (style & controlStyleManualText)
     {
         if (text != NULL)
         {
             canvas.setColor(colors[0]);

             int16_t tempX = posX, tempY = posY;
             int16_t txtLen = strlen(text);

             if (style & controlStyleCenterX)
             {
                 tempX = posX - (txtLen * font->height) / 2;
             }

             if (style & controlStyleCenterX)
             {
                 tempY = posY + ((height / 2) - font->height / 2);
             }

             text_x = tempX;
             text_y = tempY;

             string2Bitmaps(tempX, tempY, text, txtLen, true);
         }
     }
     */
    else
    {
        if (text != NULL)
        {
            int textLen = 0;

            if (style & controlStyleLimitTextWidth)
            {
                textLen = getMaxTextLengthThatFitSpecificWidth(font, text, width);
            }

            canvas.setColor(colors[0]);
            drawText(canvas, posX, text_y, font->handle, textStyle1, text, textLen);

            if (style & controlStyleUnderline && (style & controlStyleVerticalText) == 0)
            {
                drawTextUnderline(canvas, text, font, text_x, text_y, textStyle1);
            }
        }
    }

    if (value > 0 && text2 != NULL && text2[0] != 0)
    {
        text_y = text_y + lines_step_y;

        canvas.setColor(colors[3]);
        drawText(canvas, text_x, text_y, font2->handle, textStyle2, text2);

        if (style & controlStyleUnderline && (style & controlStyleVerticalText) == 0)
        {
            drawTextUnderline(canvas, text2, font, text_x, text_y, textStyle2);
        }
    }

    canvas.save();

    if ((style & controlStyleShowBitmap) && (data != NULL))
    {
        canvas.setColor(colors[0]);

        for (uint8_t i = 0; i < labelBitmapsCount; i++)
        {
            if (data->bitmaps[i].bitmapIndex > 0 &&
                data->bitmaps[i].bitmapIndex < displayBitmapsCount)
            {
                const strBitmap& bitmap = bitmaps[data->bitmaps[i].bitmapIndex];
                canvas.bitmap(data->bitmaps[i].xValue - (bitmap.width / 2),
                              data->bitmaps[i].yValue, bitmap.address,
                              (Canvas::BitmapFormat)bitmap.format, bitmap.width, bitmap.height);
            }
        }
    }

    if (style & controlStyleSpecialFx && data != NULL)
    {
        canvas.setColor(data->line.color);
        canvas.setLineWidth(8);

        canvas.line(posX + data->line.x1, posY + data->line.y1, posX + data->line.x2,
                    posY + data->line.y2);
    }

    // dots
    if (style & controlStyleSpecialFx2 && data != NULL)
    {
        const int dotSize = 3;
        const int dotSpacing = 13;
        const int dotBottomOffset = 16;
        int colorIdx = -1;

        canvas.setPointSize(16 * dotSize);

        if (data->dotIndicator.count > 0)
        {
            int dotsX = posX - (((data->dotIndicator.count - 1) * dotSpacing) / 2);
            int dotsY = posY + height - dotBottomOffset;

            for (int dot = 0; dot < data->dotIndicator.count; dot++)
            {
                int curentColorIdx = (colors[2] != 0 || colors[3] != 0)
                                       ? (data->dotIndicator.current == dot ? 2 : 3)
                                       : (data->dotIndicator.current == dot ? 0 : 1);

                if (colorIdx != curentColorIdx)
                {
                    colorIdx = curentColorIdx;
                    canvas.setColor(colors[colorIdx]);
                }

                canvas.point(dotsX + dot * dotSpacing, dotsY);
            }
        }
    }

    canvas.restore();
}

void cLabel::drawTextUnderline(Canvas& canvas,
                               const char* text,
                               const strFont* textFont,
                               uint16_t textX,
                               uint16_t textY,
                               uint16_t textStyle)
{
    textY = textY + textFont->height - (textFont->height / 5);

    int textLen = getTextWidth(textFont, text, strlen(text));

    if (textStyle & OPT_CENTERX)
    {
        textX = textX - textLen / 2;
    }

    canvas.setLineWidth(8);
    canvas.line(textX, textY, textX + textLen, textY);
}
