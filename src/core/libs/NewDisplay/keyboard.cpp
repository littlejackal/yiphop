#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "keyboardControl.h"
#include "canvasText.h"

cKeyboard::cKeyboard(strControlProperties* properties)
    : cDisplayControl(controlIdKeyboard, 1),
      keyboardShift(0)
{
    colorsCount = 3;
    colors = display.getTheme().keyboardColors;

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
    fillKeyboard();
}

cKeyboard::~cKeyboard()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cKeyboard::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cKeyboard::setText(const char* text)
{
    this->text = text;
}

void cKeyboard::setValue(int value)
{
    this->value = value;
}

void cKeyboard::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

/*
void cKeyboard::setDefaultColors(uint32_t colors[])
{
    memcpy(defaultColors, colors, colorsCount*4);
}
*/

void cKeyboard::setData(void* data)
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cKeyboard::draw(Canvas& canvas)
{
    canvas.setColor(colors[0]);
    canvas.setLineWidth(kRedFrameWidth);

    for (uint8_t i = 0; i < KEYBOARD_SIZE; i++)
    {
        if (i == 26 || i == 29)
        {
            canvas.setColor(colors[1]);
        }
        canvas.rect(keyboard[i].x, keyboard[i].y, keyboard[i].x + keyboard[i].w,
                    keyboard[i].y + keyboard[i].h);
        if (i == 26 || i == 29)
        {
            canvas.setColor(colors[0]);
        }
    }

    // A value past the keys selects the same key with Shift. Decoded here,
    // not in value: draw() runs more than once per change.
    int selected = value;
    if (selected < KEYBOARD_SIZE)
    {
        keyboardShift = 0;
    }
    else
    {
        keyboardShift = 1;
        selected -= KEYBOARD_SIZE;
    }

    canvas.setColor(colors[1]);

    char localString[2];
    localString[1] = 0;
    for (uint8_t i = 0; i < KEYBOARD_SIZE; i++)
    {
        if (i == 26 || i == 29)
        {
            canvas.setColor(colors[0]);
        }

        const char key = keyboardShift ? charOnKeyboardBig[i] : charOnKeyboardSmall[i];
        const char* label = NULL;
        if (key > 2)
        {
            localString[0] = key;
            label = localString;
        }
        else if (key == 0)
        {
            label = "Backspace";
        }
        else if (key == 1)
        {
            label = "Caps Lock";
        }
        else if (key == 2)
        {
            label = "Space";
        }
        if (label != NULL)
        {
            drawText(canvas, keyboard[i].x + keyboard[i].w / 2, keyboard[i].y + keyboard[i].h / 2,
                     textFont, OPT_CENTER, label);
        }

        if (i == 26 || i == 29)
        {
            canvas.setColor(colors[1]);
        }
    }

    if (selected >= 0 && selected < KEYBOARD_SIZE)
    {
        canvas.setColor(colors[2]);
        canvas.setLineWidth(kRedFrameWidth);
        uint16_t x0 = keyboard[selected].x - 1;
        uint16_t y0 = keyboard[selected].y - 1;
        uint16_t x1 = keyboard[selected].x + keyboard[selected].w + 1;
        uint16_t y1 = keyboard[selected].y + keyboard[selected].h + 1;
        drawOutline(canvas, x0, y0, x1, y1);
    }
}

void cKeyboard::fillKeyboard()
{

    uint16_t offset_x = width / 12;
    uint16_t offset_y = height / 4;

    for (uint8_t i = 0; i < KEYBOARD_SIZE; i++)
    {
        if (i == 0)
        {
            keyboard[i].x = posX;
            keyboard[i].y = posY;
            keyboard[i].w = offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
        else if ((i >= 1) && (i <= 9))
        {
            keyboard[i].x = keyboard[i - 1].x + offset_x;
            keyboard[i].y = posY;
            keyboard[i].w = offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
        else if (i == 10)
        {
            keyboard[i].x = keyboard[i - 1].x + offset_x;
            keyboard[i].y = posY;
            keyboard[i].w = 2 * offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
        else if ((i >= 11) && (i <= 22))
        {
            if (i == 11)
                keyboard[i].x = keyboard[0].x;
            else
                keyboard[i].x = keyboard[i - 1].x + offset_x;
            keyboard[i].y = posY + offset_y;
            keyboard[i].w = offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
        else if ((i >= 23) && (i <= 32))
        {
            if (i == 23)
                keyboard[i].x = keyboard[0].x;
            else
                keyboard[i].x = keyboard[i - 1].x + offset_x;
            keyboard[i].y = posY + 2 * offset_y;
            keyboard[i].w = offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
        else if (i == 33)
        {
            keyboard[i].x = keyboard[i - 1].x + offset_x;
            keyboard[i].y = posY + 2 * offset_y;
            keyboard[i].w = 2 * offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
        else if ((i >= 34) && (i <= 41))
        {
            if (i == 34)
                keyboard[i].x = keyboard[0].x;
            else
                keyboard[i].x = keyboard[i - 1].x + offset_x;
            keyboard[i].y = posY + 3 * offset_y;
            keyboard[i].w = offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
        else if (i == 42)
        {
            keyboard[i].x = keyboard[i - 1].x + offset_x;
            keyboard[i].y = posY + 3 * offset_y;
            keyboard[i].w = 4 * offset_x - offset_x * 0.0667;
            keyboard[i].h = offset_y * 0.9330;
        }
    }
}
