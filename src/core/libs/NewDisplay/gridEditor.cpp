#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "gridEditorControl.h"
#include "canvasText.h"

cGridEditorPopup::cGridEditorPopup(strControlProperties* properties)
    : cDisplayControl(controlIdNotePopup, 1),
      keyboardShift(0),
      noteCharPointer(NULL)
{
    colorsCount = 3;
    colors = display.getTheme().gridEditorColors;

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

    padNames = (strPadNamesGridEditor*)properties->data;

    setStyle(properties->style);
    fillpadMap();
}

cGridEditorPopup::~cGridEditorPopup()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cGridEditorPopup::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cGridEditorPopup::setText(const char* text)
{
    this->text = text;
}

void cGridEditorPopup::setValue(int value)
{
    this->value = value;
}

void cGridEditorPopup::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cGridEditorPopup::setData(void* data)
{
    padNames = (strPadNamesGridEditor*)data;
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cGridEditorPopup::draw(Canvas& canvas)
{
    canvas.setColor(colors[0]);

    for (uint8_t i = 0; i < 48; i++)
    {
        canvas.rect(padMap[i].x, padMap[i].y, padMap[i].x + padMap[i].w, padMap[i].y + padMap[i].h);
    }

    canvas.setColor(colors[1]);

    for (uint8_t i = 0; i < 48; i++)
    {
        drawText(canvas, padMap[i].x + padMap[i].w / 2, padMap[i].y + padMap[i].h / 4, textFont,
                 OPT_CENTER, padNames->noteName[i]);
        drawText(canvas, padMap[i].x + padMap[i].w / 2, padMap[i].y + 3 * padMap[i].h / 4,
                 textFont, OPT_CENTER, padNames->finetuneName[i]);
    }

    if (value >= 0)
    {
        canvas.setColor(colors[2]);
        canvas.setLineWidth(16);
        uint16_t x0 = padMap[value].x - 1;
        uint16_t y0 = padMap[value].y - 1;
        uint16_t x1 = padMap[value].x + padMap[value].w + 1;
        uint16_t y1 = padMap[value].y + padMap[value].h + 1;
        drawOutline(canvas, x0, y0, x1, y1);
    }
}

void cGridEditorPopup::fillpadMap()
{
    uint16_t offset_x = width / 12;
    uint16_t offset_y = height / 4;

    for (uint8_t i = 0; i < 48; i++)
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
