#include <inttypes.h>
#include <string.h>
#include "FT812.h"

#include "commonControls.h"
#include "display.h"
#include "displayControls.h"
#include "string.h"
#include "canvasText.h"

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
cEdit::cEdit(strControlProperties* properties)
  : cDisplayControl(controlIdEdit, 1)
{
    colorsCount = 5;
    colors = display.getTheme().editBoxColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        width = 0;
        height = 0;
        style = 0;
        value = 0;
        data = NULL;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    posX = properties->x;
    posY = properties->y;

    text = properties->text;

    value = properties->value;

    data = (properties->data) != NULL ? (strEditData*)(properties->data) : NULL;

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cEdit::~cEdit()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cEdit::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t fontIndex = FONT_INDEX_FROM_STYLE;
    fontIndex = (fontIndex >= 0) ? fontIndex : 0;
    font = &fonts[fontIndex];
}

void cEdit::setText(const char* text)
{
    this->text = text;
}

void cEdit::setValue(int value)
{
    this->value = value;
}

void cEdit::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cEdit::setData(void* data)
{
    this->data = (strEditData*)data;
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cEdit::draw(Canvas& canvas)
{
    int16_t border_x = posX - 2;

    if (style & controlStyleCenterX)
    {
        border_x = posX - (width / 2) - 1;
    }

    if (style & controlStyleBackground)
    {
        if (style & controlStyleRoundedBorder)
            canvas.setLineWidth(32);
        else
            canvas.setLineWidth(16);

        // background
        canvas.setColor(colors[4]);
        canvas.rect(border_x, posY, border_x + width, posY + height);

        // container
        canvas.setColor(colors[1]);
        canvas.rect(border_x + 10, posY + 10, border_x + width - 10, posY + height - 10);
    }
    if (style & controlStyleBorder)
    {
        canvas.setColor(colors[2]);
        canvas.setLineWidth(8);
        drawOutline(canvas, border_x - 1, posY - 1, border_x + width + 1, posY + height + 1);
    }

    if (data != NULL && data->isFrame)
    {
        canvas.setColor(colors[2]);
        canvas.setLineWidth(kRedFrameWidth);
        drawOutline(canvas, border_x - 1, posY - 1, border_x + width + 1, posY + height + 1);
    }

    canvas.setColor(colors[2]);
    canvas.setLineWidth(16);
    uint16_t localTextLength = strlen(text);
    uint16_t localTextWidth = getTextWidth(font, text, localTextLength);
    uint16_t cursorPosition = getTextWidth(font, text, value);
    uint16_t selYPos = posY + height / 2 - font->height / 2;
    uint16_t textPos = posX;

    if (textStyle & OPT_CENTERX)
    {
        textPos = posX - localTextWidth / 2;
    }
    // cursor
    uint16_t xPos = textPos + cursorPosition;
    canvas.line(xPos, selYPos, xPos, selYPos + font->height);

    if (text != NULL)
    {
        canvas.setColor(colors[0]);
        drawText(canvas, posX, posY + height / 2, font->handle, OPT_CENTER | OPT_CENTERY, text);
    }

    if (data != NULL && data->selectionWidth > 0)
    {
        canvas.setColor(colors[3]);
        canvas.setLineWidth(8);

        uint16_t selStartPosition = textPos + getTextWidth(font, text, data->selectionStart);
        uint16_t selEndPosition =
          textPos + getTextWidth(font, text, data->selectionWidth + data->selectionStart);
        canvas.rect(selStartPosition, selYPos, selEndPosition, selYPos + font->height);
        canvas.setLineWidth(16);
    }
}
