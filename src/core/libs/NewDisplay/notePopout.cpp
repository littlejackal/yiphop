#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "notePopoutControl.h"
#include "canvasText.h"

cNotePopout::cNotePopout(strControlProperties* properties)
    : cDisplayControl(controlIdNotePopup, 1),
      keyboardShift(0),
      noteCharPointer(NULL)
{
    colorsCount = 3;
    colors = display.getTheme().notePopupColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        value = -1;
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

    padNames = (strPadNames*)properties->data;

    setStyle(properties->style);
    fillpadMap();
}

cNotePopout::~cNotePopout()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cNotePopout::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cNotePopout::setText(const char* text)
{
    this->text = text;
}

void cNotePopout::setValue(int value)
{
    this->value = value;
}

void cNotePopout::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cNotePopout::setData(void* data)
{
    padNames = (strPadNames*)data;
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
extern int padToNoteIdx(int pad);
extern int noteToPadIdx(int noteIdx);
void cNotePopout::draw(Canvas& canvas)
{
    canvas.setColor(colors[0]);

    for (uint8_t i = 0; i < PADMAP_SIZE; i++)
    {
        canvas.rect(padMap[i].x, padMap[i].y, padMap[i].x + padMap[i].w, padMap[i].y + padMap[i].h);
    }

    canvas.setColor(colors[1]);

    for (uint8_t i = 0; i < PADMAP_SIZE; i++)
    {
        drawText(canvas, padMap[i].x + padMap[i].w / 2, padMap[i].y + padMap[i].h / 2, textFont,
                 OPT_CENTER, padNames->name[i]);
    }

    if (value >= 0)
    {
        const int padIdx = value;
        canvas.setColor(colors[2]);
        canvas.setLineWidth(kRedFrameWidth);
        uint16_t x0 = padMap[padIdx].x - 1;
        uint16_t y0 = padMap[padIdx].y - 1;
        uint16_t x1 = padMap[padIdx].x + padMap[padIdx].w + 1;
        uint16_t y1 = padMap[padIdx].y + padMap[padIdx].h + 1;
        drawOutline(canvas, x0, y0, x1, y1);
    }
}

void cNotePopout::fillpadMap()
{
    uint16_t offset_x = width / 12;
    uint16_t offset_y = height / 4;

    for (uint8_t i = 0; i < PADMAP_SIZE; i++)
    {
        if (i <= 11)
        {
            if (i == 0)
                padMap[i].x = posX;
            else
                padMap[i].x = padMap[i - 1].x + offset_x;

            padMap[i].y = posY;
            padMap[i].w = offset_x - offset_x * 0.0667;
            padMap[i].h = offset_y * 0.9330;
        }
        else if (i >= 12 && (i <= 23))
        {
            if (i == 12)
                padMap[i].x = padMap[0].x;
            else
                padMap[i].x = padMap[i - 1].x + offset_x;

            padMap[i].y = posY + offset_y;
            padMap[i].w = offset_x - offset_x * 0.0667;
            padMap[i].h = offset_y * 0.9330;
        }
        else if ((i >= 24) && (i <= 35))
        {
            if (i == 24)
                padMap[i].x = padMap[0].x;
            else
                padMap[i].x = padMap[i - 1].x + offset_x;

            padMap[i].y = posY + 2 * offset_y;
            padMap[i].w = offset_x - offset_x * 0.0667;
            padMap[i].h = offset_y * 0.9330;
        }
        else if ((i >= 36) && (i <= 47))
        {
            if (i == 36)
                padMap[i].x = padMap[0].x;
            else
                padMap[i].x = padMap[i - 1].x + offset_x;

            padMap[i].y = posY + 3 * offset_y;
            padMap[i].w = offset_x - offset_x * 0.0667;
            padMap[i].h = offset_y * 0.9330;
        }
    }
}
