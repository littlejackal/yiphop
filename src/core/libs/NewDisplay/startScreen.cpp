
#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "startScreenControl.h"
#include "canvasText.h"

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
cStartScreen::cStartScreen(strControlProperties* properties)
  : cDisplayControl(controlIdStartScreen, 1)
{
    colorsCount = 2;
    colors = display.getTheme().startScreenColors;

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

    data = (char*)(properties->data);

    setStyle(properties->style);
}

cStartScreen::~cStartScreen()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cStartScreen::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cStartScreen::setText(const char* text)
{
    this->text = text;
}

void cStartScreen::setValue(int value)
{
    this->value = value;
}

void cStartScreen::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cStartScreen::setData(void* data)
{
    data = (char*)(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cStartScreen::draw(Canvas& canvas)
{
    const strBitmap& logo = bitmaps[0];

    canvas.save();
    canvas.bitmap((800 / 2) - (logo.width / 2), 100, logo.address,
                  (Canvas::BitmapFormat)logo.format, logo.width, logo.height);

    uint16_t barWidth = (5 * width) / 7;
    uint16_t barX = posX + (width / 7);

    uint16_t barHeight = 3;
    uint16_t barY = posY + ((3 * height) / 6);

    uint16_t textX = posX + (width / 2);
    uint16_t textY = posY + ((2 * height) / 7);

    if (value < 0)
        value = 0;
    else if (value > 100)
        value = 100;

    uint16_t barFillY = (barWidth * value) / 100;

    canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);

    canvas.setColor(colors[1]);
    canvas.setLineWidth(16);
    canvas.rect(barX + 1, barY + 1, barX + barFillY - 1, barY + barHeight - 1);

    canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);

    canvas.setColor(colors[0]);
    if (text != NULL)
    {
        drawText(canvas, textX, textY, textFont, OPT_CENTER, text);
    }
    if (data != NULL)
    {
        drawText(canvas, 10, 457, textFont, 0, "v");
        drawText(canvas, 22, 457, textFont, 0, data);
    }

    canvas.restore();
}
