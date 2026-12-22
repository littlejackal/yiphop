#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "paramValueList.h"
#include "canvasText.h"

cParamValueList::cParamValueList(strControlProperties* properties)
    : cDisplayControl(controlIdParamValueList, 1),
      listAnimationStep(0),
      animMode(-1),
      animDir(0)
{
    colorsCount = 7;
    colors = display.getTheme().activeListColors;

    listPosition = 0;

    listAnimationStep = 0;
    disableBar = 0;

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

    // text = properties->text;
    value = properties->value;

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);

    setData(properties->data);
}

cParamValueList::~cParamValueList()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cParamValueList::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0)
                // | (style & controlStyleCenterY ? OPT_CENTERY : 0)
                | (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    font = &fonts[textFont];

    // textFont = FONT_INDEX_FROM_STYLE;
    // textFont = (textFont>=0) ? textFont : 0;
    // textFont =  fonts[textFont].handle;
}

void cParamValueList::setText(const char* text)
{
    this->text = text;
}

void cParamValueList::setValue(int value)
{
    if (value >= list->length)
    {
        if (list->length > 0)
            listPosition = list->length - 1;
        else
            listPosition = 0;

        disableBar = 0;
    }
    else if (value < 0)
    {
        listPosition = 0;
        disableBar = 1;
    }
    else
    {
        listPosition = value;
        disableBar = 0;
    }
}

void cParamValueList::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

/*
void cParamValueList::setDefaultColors(uint32_t* colors)
{
    memcpy(defaultColors, colors, colorsCount*4);
}
*/

void cParamValueList::setData(void* data)
{
    if (data == NULL)
        return;
    list = (strParamValueList*)data;

    if (list->start < 0)
    {
        list->start = 0;
        listPosition = 0;
        disableBar = 1;
    }
    else
    {
        listPosition = list->start;
        disableBar = 0;
    }

    if (listPosition == 0) // pierwsza pozycja listy*
    {
        barPos = 0;
        textListPos = 0;
    }
    else if (listPosition == 1) // druga pozycja listy
    {
        barPos = 1;
        textListPos = 0;
    }
    else if (listPosition >= list->length - 1) // ostatnia pozycja listy
    {
        barPos = (list->length > list->linesCount ? list->linesCount - 1 : list->length - 1);
        textListPos = (list->length > list->linesCount ? list->length - (list->linesCount) : 0);
    }
    else if (listPosition >= list->length - 2) // przed ostatnia pozycja listy
    {
        barPos = (list->length > list->linesCount ? list->linesCount - 2 : list->length - 2);
        textListPos = (list->length > list->linesCount ? list->length - (list->linesCount) : 0);
    }
    else
    {
        barPos = (list->length > list->linesCount
                    ? (listPosition > list->linesCount - 2 ? list->linesCount - 2 : listPosition)
                    : listPosition);
        textListPos =
          (list->length > list->linesCount
             ? (listPosition > list->linesCount - 2 ? listPosition - (list->linesCount - 2) : 0)
             : 0);
    }
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
// One refresh's state changes: the scroll animation and the refresh flag.
// draw() may run more than once for one refresh, so it only reads them.
void cParamValueList::advance()
{
    animMode = -1;
    animDir = 0;
    if (list == NULL)
        return;

    const int16_t h_row = 27;

    if (list->start == listPosition)
    {
        listAnimationStep = 0;
        highPrioRefresh = false;
        return;
    }

    int8_t dir, mode;   // kieurnek przewijania ; tryb/rodzaj przewijania
    uint16_t diffrence; // skok belki/listy w pixelach przy jedym odsiwezeniu listy

    // okreslenie kierunku i skoku listy
    if (list->start > listPosition)
    {
        dir = -1;
        diffrence = list->start - listPosition;
    }
    else
    {
        dir = 1;
        diffrence = listPosition - list->start;
    }

    if (diffrence > 8)
        diffrence = 75;
    else if (diffrence > 4)
        diffrence = 50;
    else if (diffrence > 1)
        diffrence = 25;
    else
        diffrence = 8; // 2;

    mode = 0;
    if (barPos == 0 || barPos == list->linesCount - 1)
        mode = 0;
    else if (barPos == 1)
        mode = ((dir == 1 || list->start == 1) ? 0 : 1);
    else if (barPos == list->linesCount - 2)
        mode = ((dir == -1 || list->start == list->length - 2) ? 0 : 1);
    else
        mode = 0;

    if (mode == 0) // ruch belka(mode = 0)
    {
        listAnimationStep = listAnimationStep + (dir * diffrence);
        if (listAnimationStep >= h_row)
        {
            listAnimationStep = 0;
            barPos = barPos + 1;
            list->start = list->start + 1;
        }
        else if (listAnimationStep <= -1 * h_row)
        {
            listAnimationStep = 0;
            barPos = barPos - 1;
            list->start = list->start - 1;
        }
    }
    else // ruch tekstem(mode = 1)
    {
        listAnimationStep = listAnimationStep + (dir * diffrence);
        if (listAnimationStep >= h_row)
        {
            listAnimationStep = 0;
            list->start = list->start + 1;
            textListPos = textListPos + 1;
        }
        else if (listAnimationStep <= -1 * h_row)
        {
            listAnimationStep = 0;
            list->start = list->start - 1;
            textListPos = textListPos - 1;
        }
    }

    highPrioRefresh = true;
    animMode = mode;
    animDir = dir;
}

void cParamValueList::drawRow(Canvas& canvas, int16_t rowIdx, int16_t x, int16_t xEnd, int16_t y)
{
    canvas.setColor((!disableBar && rowIdx == list->start) ? colors[5] : colors[4]);
    drawText(canvas, x, y, font->handle, OPT_CENTERY, *(list->params + rowIdx));
    drawText(canvas, xEnd, y, font->handle, OPT_RIGHTX | OPT_CENTERY, *(list->values + rowIdx));
}

void cParamValueList::draw(Canvas& canvas)
{
    if (list == NULL)
        return;

    // int16_t posX = this->posX;
    int16_t posY = this->posY;

    if (style & controlStyleCenterY)
    {
        posY = this->posY - (height / 2);
    }

    int16_t x_pos = posX + 3, y_pos, h_row = 27; // font->height+8;
    int16_t x_pos_end = x_pos + width - 6;
    uint8_t lines;

    if (list->length > list->linesCount)
    {
        x_pos_end -= 7;
    }

    // tlo listy
    if (style & controlStyleBackground)
    {
        canvas.setColor(colors[3]);
        canvas.setLineWidth(16);
        canvas.rect(posX, posY, posX + width, posY + height);

        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);

        if (style & controlStyleBottomShadow)
        {
            canvas.save();
            uint16_t grad_y = posY + height - 10;
            uint16_t grad_h = 12;
            canvas.setClip(posX, grad_y, width + 1, grad_h);
            canvas.gradient(0, grad_y, colors[3], 0, grad_y + grad_h, 0x0);
            canvas.restore();
        }

        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
    }

    posY += 4;

    const int8_t mode = animMode;
    const int8_t dir = animDir;

    if (!disableBar)
    {
        y_pos = posY + (barPos * h_row) + (mode == 0 ? listAnimationStep : 0);

        // ramka
        if (list->valueEditActive)
        {
            x_pos = x_pos_end - ((x_pos_end - x_pos) / 3);
            canvas.setColor(display.getTheme().frameColors[0]);
        }
        else
        {
            canvas.setColor(colors[0]);
        }

        canvas.setLineWidth(kRedFrameWidth);
        drawOutline(canvas, x_pos, y_pos, x_pos_end, y_pos + h_row);
    }

    // lista tekstow
    x_pos = posX + 13;
    y_pos = posY + h_row / 2 + (mode == 1 ? ((-1 * h_row) - listAnimationStep) : 0);

    lines = (list->length >= list->linesCount) ? list->linesCount : list->length;

    canvas.save();
    canvas.setColor(colors[4]);
    canvas.setClip(posX, posY, x_pos_end - posX, h_row * list->linesCount);

    x_pos_end -= 7;

    if (mode == 1 && dir == 1) // tekst porusza sie w gore (wartosci w dol)
    {
        y_pos += h_row;

        for (int8_t i = 0; i < lines; i++)
        {
            drawRow(canvas, i + textListPos, x_pos, x_pos_end, y_pos + (i * h_row));
        }
    }
    else if (mode == 1 && dir == -1) // tekst porusza sie w dol (wartosci w gore)
    {
        for (int8_t i = 0; i < (lines + 1); i++)
        {
            int16_t table_offset = textListPos - 1;
            if (table_offset < 0)
                table_offset = 0;

            drawRow(canvas, i + table_offset, x_pos, x_pos_end, y_pos + (i * h_row));
        }
    }
    else
    {
        for (uint8_t i = 0; i < lines; i++)
        {
            drawRow(canvas, i + textListPos, x_pos, x_pos_end, y_pos + (i * h_row));
        }
    }

    canvas.restore();

    // pasek przewijania
    if (list->length > list->linesCount)
    {
        int16_t y_length = ((height - 14) * list->linesCount) / list->length;
        y_pos = posY + 6 + (list->start * ((height - 14) - y_length)) / list->length;

        canvas.setColor(colors[6]);
        canvas.setLineWidth(16);
        canvas.rect(posX + (width - 6), posY + 4, posX + (width - 3), (posY + height) - 10);

        canvas.setColor(colors[2]);
        canvas.setLineWidth(8);
        canvas.line(posX + (width - 5), y_pos, posX + (width - 5), y_pos + y_length);
        canvas.line(posX + (width - 4), y_pos, posX + (width - 4), y_pos + y_length);
        canvas.setLineWidth(16);
    }
}
