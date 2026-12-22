#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "list.h"
#include "canvasText.h"

#include "Tracker.h"
#include <string.h>

#define TEXT_SCROLL_SPEED_DIV 30
#define TEXT_SCROLL_SPACER    30
#define TEXT_SCROLL_FONT_WIDTH_CORRECTION                                                          \
    (-2) // strFont::width has to be corrected to be used for stride calculation

cList::cList(strControlProperties* properties)
    : cDisplayControl(controlIdList, 1),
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

    textScrollTime = 0;

    setStyle(properties->style);

    setData(properties->data);
}

cList::~cList()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cList::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0)
                // | (style & controlStyleCenterY ? OPT_CENTERY : 0)
                | (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    font = &fonts[textFont];
}

void cList::setText(const char* text)
{
    this->text = text;
}

void cList::setValue(int value)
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

void cList::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cList::setData(void* data)
{
    if (data == NULL)
        return;
    list = (strList*)data;
    listAnimationStep = 0;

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
// One refresh's state changes: the scroll animation, the marquee of a
// selected name too long for its line, and the refresh flags. draw() may run
// more than once for one refresh, so it only reads them.
void cList::advance()
{
    animMode = -1;
    animDir = 0;
    if (list == NULL)
        return;

    Timer* timer = Tracker::getInstance()->getPlatform()->getTimer();
    const int16_t h_row = 27;

    if (textScrollTimeStart != 0)
    {
        textScrollTime = timer->millis() / TEXT_SCROLL_SPEED_DIV;
    }

    if (list->start == listPosition)
    {
        listAnimationStep = 0;
        autoRefresh = false;
        highPrioRefresh = false;

        if (textScrollItem != list->start)
        {
            textScrollTimeStart = 0;
            textScrollItem = list->start;
        }

        // The selected name scrolls when it is on screen and too wide.
        const uint8_t lines = (list->length >= list->linesCount) ? list->linesCount : list->length;
        size_t textMaxWidth = list->lineWidthMax;
        if (textMaxWidth > 0 && textScrollItem >= textListPos &&
            textScrollItem < textListPos + lines)
        {
            const char* text = *(list->data + textScrollItem);
            size_t textWidth = getTextWidth((strFont*)font, text, strlen(text));
            if (textWidth > textMaxWidth)
            {
                if (textScrollTimeStart == 0)
                {
                    textScrollTimeStart = timer->millis() / TEXT_SCROLL_SPEED_DIV;
                    textScrollTime = textScrollTimeStart;
                }
                autoRefresh = true;
            }
        }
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
            if (textListPos != 0)
            {
                textListPos = textListPos - 1;
            }
        }
    }
    highPrioRefresh = true;
    animMode = mode;
    animDir = dir;
}

void cList::setRowColor(Canvas& canvas, uint16_t rowIdx)
{
    if (list->selectTab != NULL && list->selectTab[rowIdx])
    {
        canvas.setColor(colors[5] != colors[4] ? colors[5] : display.getTheme().red);
    }
    else if (!disableBar && rowIdx == list->start)
    {
        canvas.setColor(colors[5]);
    }
    else
    {
        canvas.setColor(colors[4]);
    }
}

void cList::draw(Canvas& canvas)
{
    if (list == NULL)
        return;

    // int16_t posX = this->posX;
    int16_t posY = this->posY;

    if (style & controlStyleCenterY)
    {
        posY = this->posY - (height / 2);
    }

    int16_t x_pos = posX, y_pos, h_row = 27; // font->height+8;
    uint16_t w_bar = width - 6;              // szerokosc ramki
    uint8_t lines;

    if (list->length > list->linesCount)
        w_bar = width - 13;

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

    posY += 4; // top margin

    const int8_t mode = animMode;
    const int8_t dir = animDir;

    if (!disableBar)
    {
        x_pos = posX + 3;
        y_pos = posY + (barPos * h_row) + (mode == 0 ? listAnimationStep : 0);

        // ramka
        if (list->selectionActive)
        {
            canvas.setColor(colors[1]);
        }
        else
        {
            canvas.setColor(colors[0]);
        }

        canvas.setLineWidth(kRedFrameWidth);
        drawOutline(canvas, x_pos, y_pos, x_pos + w_bar, y_pos + h_row);

        // set back old width 8, to avoid regressions
        // TRK-205 b#2
        canvas.setLineWidth(8);
    }

    // lista tekstow
    x_pos = posX + 13;
    y_pos = posY + h_row / 2 + (mode == 1 ? ((-1 * h_row) - listAnimationStep) : 0);

    lines = (list->length >= list->linesCount) ? list->linesCount : list->length;

    canvas.save();
    canvas.setColor(colors[4]);
    canvas.setClip(posX, posY, w_bar, h_row * list->linesCount);

    if (mode < 0)
    {
        for (uint8_t i = 0; i < lines; i++)
        {
            uint16_t rowIdx = i + textListPos;
            setRowColor(canvas, rowIdx);

            const char* text = *(list->data + rowIdx);
            size_t textMaxWidth = list->lineWidthMax;
            int xOfs = 0;
            bool scrollActive = false;
            size_t textLen = strlen(text);
            size_t textWidth = 0;

            if (textMaxWidth > 0 && textScrollItem == i + textListPos)
            {
                textWidth = getTextWidth((strFont*)font, text, textLen);
                if (textWidth > textMaxWidth)
                {
                    uint32_t deltaTime = (textScrollTime - textScrollTimeStart);
                    deltaTime = deltaTime < 11
                                  ? (deltaTime * deltaTime) / 30
                                  : deltaTime - 7; // smooth out start with quadratic function
                    xOfs = deltaTime % (textWidth + TEXT_SCROLL_SPACER);
                    scrollActive = true;

                    canvas.setClip(x_pos, y_pos + (i * h_row) - h_row / 2, list->lineWidthMax, h_row);
                }
            }
            else
            {
                textLen = list->lineTextLenMax;
            }

            drawText(canvas, x_pos - xOfs, y_pos + (i * h_row), font->handle,
                     textStyle | OPT_CENTERY, text, textLen);

            if (scrollActive)
            {
                // display wrap-around
                size_t currentTextLen = textWidth + TEXT_SCROLL_SPACER;
                textMaxWidth = list->lineWidthMax - currentTextLen;
                if (textMaxWidth > 0)
                {
                    drawText(canvas, x_pos - xOfs + currentTextLen, y_pos + (i * h_row),
                             font->handle, textStyle | OPT_CENTERY, *(list->data + rowIdx),
                             list->lineTextLenMax);
                }

                canvas.setClip(posX, posY, w_bar, h_row * list->linesCount);
            }
        }
    }
    else if (mode == 1 && dir == 1) // tekst porusza sie w gore (wartosci w dol)
    {
        y_pos += h_row;

        for (int8_t i = 0; i < lines; i++)
        {
            uint16_t rowIdx = i + textListPos;
            setRowColor(canvas, rowIdx);
            drawText(canvas, x_pos, y_pos + (i * h_row), font->handle, textStyle | OPT_CENTERY,
                     *(list->data + rowIdx), list->lineTextLenMax);
        }
    }
    else if (mode == 1 && dir == -1) // tekst porusza sie w dol (wartosci w gore)
    {
        for (int8_t i = 0; i < (lines + 1); i++)
        {
            int16_t table_offset = textListPos - 1;
            if (table_offset < 0)
                table_offset = 0;

            uint16_t rowIdx = i + table_offset;
            setRowColor(canvas, rowIdx);
            drawText(canvas, x_pos, y_pos + (i * h_row), font->handle, textStyle | OPT_CENTERY,
                     *(list->data + rowIdx), list->lineTextLenMax);
        }
    }
    else if (mode == 0)
    {
        for (uint8_t i = 0; i < lines; i++)
        {
            uint16_t rowIdx = i + textListPos;
            setRowColor(canvas, rowIdx);
            drawText(canvas, x_pos, y_pos + (i * h_row), font->handle, textStyle | OPT_CENTERY,
                     *(list->data + rowIdx), list->lineTextLenMax);

            if (list->icon.useSpecialIcons)
            {
                if ((list->icon.iconPositionInList) == i + textListPos)
                {
                    const strBitmap& icon = bitmaps[list->icon.iconNum];
                    canvas.bitmap(x_pos, y_pos + ((i * h_row) - icon.height / 2 + 1),
                                  icon.address, (Canvas::BitmapFormat)icon.format, icon.width,
                                  icon.height);
                }
            }
        }
    }

    canvas.restore();

    // pasek przewijania
    if (list->length > list->linesCount)
    {
        int16_t y_length = ((height - 14) * list->linesCount) / list->length;
        if (y_length < 2)
        {
            y_length = 2;
        }
        y_pos = posY + 6 + (list->start * ((height - 14) - y_length)) / list->length;

        canvas.setColor(colors[6]);
        canvas.setLineWidth(16);
        canvas.rect(posX + (width - 6), posY + 4, posX + (width - 3), (posY + height) - 10);

        canvas.setColor(colors[2]);
        canvas.setLineWidth(8);
        canvas.line(posX + (width - 5), y_pos, posX + (width - 5), y_pos + y_length);
        canvas.line(posX + (width - 4), y_pos, posX + (width - 4), y_pos + y_length);
    }
}
