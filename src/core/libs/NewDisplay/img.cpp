#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"

#include "display.h"
#include "displayControls.h"
#include "imgControl.h"

cImg::cImg(strControlProperties* properties)
    : cDisplayControl(controlIdImg, 1),
      ringHeadRow(NULL)
{
    colorsCount = 0;
    colors = NULL;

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
}

cImg::~cImg()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cImg::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cImg::setText(const char* text)
{
    this->text = text;
}

void cImg::setValue(int value)
{
    this->value = value;
}

void cImg::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cImg::setData(void* data)
{
    ringHeadRow = static_cast<const uint8_t*>(data);
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cImg::draw(Canvas& canvas)
{
    if (value < 300000 || value > 1000000)
    {
        return;
    }

    int16_t x = posX, y = posY;

    if (style & controlStyleCenterX)
    {
        x = posX - getProps.Width / 2;
    }
    if (style & controlStyleCenterY)
    {

        y = posY - getProps.Height / 2;
    }

    canvas.save();
    canvas.setColor(0xffffff);

    if (ringHeadRow != NULL && getProps.Height >= 16)
    {
        const uint32_t visibleRows = getProps.Height / 16u;
        const uint32_t ringSlots = visibleRows + 1u;
        const uint32_t head = (*ringHeadRow) % ringSlots;
        const uint32_t rowBytes = getProps.Width * 16u * 2u;
        const uint32_t topRows = (ringSlots - head < visibleRows) ? (ringSlots - head) : visibleRows;
        const uint32_t botRows = visibleRows - topRows;
        const uint32_t topH = topRows * 16u;

        canvas.bitmap(x, y, value + head * rowBytes, Canvas::kRGB565, getProps.Width, topH);

        if (botRows > 0)
        {
            const uint32_t botH = botRows * 16u;
            canvas.bitmap(x, y + static_cast<int16_t>(topH), value, Canvas::kRGB565,
                          getProps.Width, botH);
        }

        canvas.restore();
        return;
    }

    // A white backing, then the image. (controlStyleTransformImg, a
    // horizontal squeeze, is set by no screen and was not kept.)
    canvas.rect(x, y, x + getProps.Width, y + getProps.Height);
    canvas.bitmap(x, y, value, Canvas::kRGB565, getProps.Width, getProps.Height);

    canvas.restore();
}
