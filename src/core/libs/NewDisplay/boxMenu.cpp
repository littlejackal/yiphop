
#include <inttypes.h>
#include "FT812.h"

#include "boxMenuControl.h"
#include "canvasText.h"
#include "display.h"

#include <string.h>

cBoxMenu::cBoxMenu(strControlProperties* properties)
  : cDisplayControl(controlIdBoxMenu, 1)
{
    colorsCount = 7;
    colors = display.getTheme().miniBoxMenuColors;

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

    data = (strBoxMenuData*)(properties->data);

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cBoxMenu::~cBoxMenu()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cBoxMenu::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    font = &fonts[textFont];
}

void cBoxMenu::setText(const char* text)
{
    this->text = text;
}

void cBoxMenu::setValue(int value)
{
    this->value = value;
}

void cBoxMenu::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cBoxMenu::setData(void* data)
{
    this->data = (strBoxMenuData*)(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cBoxMenu::draw(Canvas& canvas)
{
    if (data == NULL)
    {
        return;
    }

    int colorIdx = -1;
    int boxSpacing = 3;
    int boxW = (width - ((data->columnsCount + 1) * boxSpacing)) / data->columnsCount;
    int boxH = (height - ((data->rowsCount + 1) * boxSpacing)) / data->rowsCount;
    int frameX = posX;
    int frameY = posY;

    canvas.save();

    // bg

    canvas.setColor(colors[3]);
    canvas.rect(posX, posY, posX + boxSpacing + (boxSpacing + boxW) * data->columnsCount,
                posY + boxSpacing + (boxSpacing + boxH) * data->rowsCount);

    // squares

    for (int column = 0; column < data->columnsCount; column++)
    {
        for (int row = 0; row < data->rowsCount; row++)
        {
            int currentBoxIdx = row * data->columnsCount + column;
            int curentColorIdx = currentBoxIdx == value ? 2 : 1;

            if (colorIdx != curentColorIdx)
            {
                colorIdx = curentColorIdx;
                canvas.setColor(colors[colorIdx]);
            }

            int boxX = posX + boxSpacing + (boxSpacing + boxW) * column;
            int boxY = posY + boxSpacing + (boxSpacing + boxH) * row;

            canvas.rect(boxX, boxY, boxX + boxW, boxY + boxH);

            if (currentBoxIdx == value)
            {
                frameX = boxX;
                frameY = boxY;
            }
        }
    }

    // text

    colorIdx = 0;
    canvas.setColor(colors[colorIdx]);

    for (int column = 0; column < data->columnsCount; column++)
    {
        for (int row = 0; row < data->rowsCount; row++)
        {
            int currentBoxIdx = row * data->columnsCount + column;

            if (data->textList[currentBoxIdx] == NULL)
            {
                continue;
            }

            int textX = posX + boxSpacing + (boxSpacing + boxW) * column + boxW / 2;
            int textY = posY + boxSpacing + (boxSpacing + boxH) * row + boxH / 2;

            char* text = data->textList[currentBoxIdx];
            int textLen = strlen(text);
            char* spacePtr = NULL;

            if (getTextWidth(font, data->textList[currentBoxIdx], textLen) + 10 > boxW)
            {
                spacePtr = strchr(text, ' ');
                if (spacePtr != NULL)
                {
                    textLen = spacePtr - text;
                    textY -= font->height / 2;
                }
            }

            drawText(canvas, textX, textY, font->handle, textStyle, data->textList[currentBoxIdx],
                     textLen);

            if (spacePtr != NULL)
            {
                textY += font->height;
                drawText(canvas, textX, textY, font->handle, textStyle, spacePtr + 1);
            }
        }
    }

    // dots

    if (data->modes != NULL)
    {
        const int dotSize = 3;
        const int dotSpacing = 13;
        const int dotBottomOffset = 12;

        canvas.setPointSize(16 * dotSize);

        for (int column = 0; column < data->columnsCount; column++)
        {
            for (int row = 0; row < data->rowsCount; row++)
            {
                int currentBoxIdx = row * data->columnsCount + column;
                if (data->modes[currentBoxIdx] != NULL && data->modes[currentBoxIdx]->count > 0)
                {
                    int boxX = posX + boxSpacing + (boxSpacing + boxW) * column;
                    int boxY = posY + boxSpacing + (boxSpacing + boxH) * row;

                    int dotsX = (boxX + (boxW / 2)) -
                                (((data->modes[currentBoxIdx]->count - 1) * dotSpacing) / 2);
                    int dotsY = boxY + boxH - dotBottomOffset;

                    for (int dot = 0; dot < data->modes[currentBoxIdx]->count; dot++)
                    {
                        int curentColorIdx = data->modes[currentBoxIdx]->current == dot ? 6 : 5;

                        if (colorIdx != curentColorIdx)
                        {
                            colorIdx = curentColorIdx;
                            canvas.setColor(colors[colorIdx]);
                        }

                        canvas.point(dotsX + dot * dotSpacing, dotsY);
                    }
                }
            }
        }

    }

    // frame

    canvas.setColor(colors[4]);
    canvas.setLineWidth(kRedFrameWidth);
    drawOutline(canvas, frameX, frameY, frameX + boxW, frameY + boxH);

    canvas.restore();
}
