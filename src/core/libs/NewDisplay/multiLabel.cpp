#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "multiLabelControl.h"
#include "canvasText.h"

#include <string.h>

cMultiLabel::cMultiLabel(strControlProperties* properties)
  : cDisplayControl(controlIdMultiLabel, 1)
{
    colorsCount = 3;
    colors = display.getTheme().defaultTextColors;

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

    data = (strMultiLabelData*)(properties->data);

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cMultiLabel::~cMultiLabel()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cMultiLabel::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    uint32_t fontIndex = FONT_INDEX_FROM_STYLE;
    font = &fonts[fontIndex];
}

void cMultiLabel::setText(const char* text)
{
    this->text = text;
}

void cMultiLabel::setValue(int value)
{
    this->value = value;
}

void cMultiLabel::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cMultiLabel::setData(void* data)
{
    this->data = (strMultiLabelData*)(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cMultiLabel::draw(Canvas& canvas)
{
    int16_t border_x = posX; //, border_y = posY-2;
    int16_t border_y = posY;
    int16_t lines_space = font->height;

    int16_t text_y = posY + data->yOffset / 2;
    int16_t text_h = height - data->yOffset - data->yForFxTextHole;

    if (data->textLinesCount > 0 && data->textLinesCount < 6 && height > font->height)
    {
        lines_space = (text_h - font->height * data->textLinesCount) / (data->textLinesCount + 1);
    }

    if (style & controlStyleCenterX)
    {
        border_x = posX - (width / 2);
    }
    if (style & controlStyleCenterY)
    {
        border_y = posY - (height / 2);
        text_y = text_y + lines_space + font->height / 2;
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

        uint16_t ccRectHeight = ((height - data->yForFxTextHole) * 1) / 5;
        uint16_t ccRectY = border_y;

        uint16_t performanceRectHeight = ((height - data->yForFxTextHole) * 4) / 5;
        uint16_t performanceRectY = border_y + ccRectHeight + data->yForFxTextHole;

        canvas.rect(border_x, ccRectY, border_x + width, ccRectY + ccRectHeight);
        canvas.rect(border_x, performanceRectY, border_x + width,
                    performanceRectY + performanceRectHeight);

        if (style & controlStyleBottomShadow)
        {
            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);

            canvas.save();
            uint16_t grad_y = posY + height - 10;
            uint16_t grad_h = 12;
            canvas.setClip(border_x, grad_y, width + 1, grad_h);
            canvas.gradient(0, grad_y, colors[1], 0, grad_y + grad_h, 0x0);
            canvas.restore();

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

        canvas.setLineWidth(24);

        drawOutline(canvas, border_x, border_y, border_x + width, border_y + height);
    }

    uint8_t ccIdx = data->textLinesCount - 1;

    if (data->text[ccIdx] != NULL && *data->text[ccIdx] != 0)
    {

        if (data->selected > 0 && data->selected - 1 == ccIdx)
            canvas.setColor(colors[2]);
        else
            canvas.setColor(colors[0]);

        drawText(canvas, posX + data->xOffset, text_y, font->handle, textStyle, data->text[ccIdx]);
    }

    uint16_t ccRectHeight = ((height - data->yForFxTextHole) * 1) / 5;
    text_y = border_y + ccRectHeight + data->yForFxTextHole + data->yOffset / 2;

    for (uint8_t i = 0; i < (data->textLinesCount - 1); i++)
    {
        if (data->text[i] != NULL && *data->text[i] != 0)
        {

            if (data->selected > 0 && data->selected - 1 == i)
                canvas.setColor(colors[2]);
            else
                canvas.setColor(colors[0]);

            drawText(canvas, posX + data->xOffset, text_y, font->handle, textStyle,
                     data->text[i]);
        }

        text_y = text_y + (lines_space + font->height);
    }
}
