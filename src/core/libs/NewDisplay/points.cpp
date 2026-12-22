#include <stddef.h>
#include <inttypes.h>
#include "FT812.h"
#include "Canvas.h"

#include "display.h"
#include "displayControls.h"
#include "pointsControl.h"

cPoints::cPoints(strControlProperties* properties)
  : cDisplayControl(controlIdPoints, 1)
{
    colorsCount = 4;
    colors = display.getTheme().waveformPointsColors;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        text = NULL;
        points = NULL;
        value = 0;
        width = 0;
        height = 0;
        style = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    points = (strTrackerPoints*)properties->data;

    posX = properties->x;
    posY = properties->y;

    text = properties->text;
    value = properties->value;

    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cPoints::~cPoints()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cPoints::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    textFont = fonts[textFont].handle;
}

void cPoints::setText(const char* text)
{
    this->text = text;
}

void cPoints::setValue(int value)
{
}

void cPoints::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cPoints::setData(void* data)
{
    points = (strTrackerPoints*)data;
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cPoints::draw(Canvas& canvas)
{
    if (points == NULL)
    {
        return;
    }

    canvas.save();
    canvas.setColor(colors[0]);

    if (points->pointsType == 0)
    {
        uint16_t start = points->startPoint + posX;
        uint16_t end = points->endPoint + posX;
        // tlo start - end
        canvas.setColor(colors[1]);
        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOne);
        canvas.setLineWidth(16);

        canvas.rect((points->startPoint >= 0) ? start : posX, posY,
                    (points->endPoint >= 0) ? end : posX + width, posY + height);

        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
    }
    else if (points->pointsType > 0 && (points->loopPoint1 >= 0 || points->loopPoint2 >= 0))
    {
        uint16_t loop1 = points->loopPoint1 + posX;
        uint16_t loop2 = points->loopPoint2 + posX;
        // tlo loop
        canvas.setColor(colors[1]);
        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOne);
        canvas.setLineWidth(16);

        canvas.rect((points->loopPoint1 >= 0) ? loop1 : posX, posY,
                    (points->loopPoint2 >= 0) ? loop2 : posX + width, posY + height);

        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);


        if (points->loopPoint1 >= 0)
        {
            if (points->selected & selectLoop1)
            {
                canvas.setColor(points->zerocrossed & loop1Zerocrossed ? colors[3] : colors[2]);
            }
            else
            {
                canvas.setColor(colors[0]);
            }

            // loop point 1
            drawPoint(canvas, loop1, posY, height, false, true);
        }
        if (points->loopPoint2 >= 0)
        {
            if (points->selected & selectLoop2)
            {
                canvas.setColor(points->zerocrossed & loop2Zerocrossed ? colors[3] : colors[2]);
            }
            else
            {
                canvas.setColor(colors[0]);
            }

            // loop point 2
            drawPoint(canvas, loop2, posY, height, false, false);
        }
    }

    if (points->startPoint >= 0)
    {
        uint16_t startPos = points->startPoint + posX;

        if (points->selected & selectStart)
        {
            canvas.setColor(points->zerocrossed & startZerocrossed ? colors[3] : colors[2]);
        }
        else
        {
            canvas.setColor(colors[0]);
        }

        // start point
        drawPoint(canvas, startPos, posY, height, true, true);
    }

    if (points->endPoint >= 0)
    {
        uint16_t endPos = points->endPoint + posX;

        if (points->selected & selectEnd)
        {
            canvas.setColor(points->zerocrossed & endZerocrossed ? colors[3] : colors[2]);
        }
        else
        {
            canvas.setColor(colors[0]);
        }
        // end point
        drawPoint(canvas, endPos, posY, height, true, false);
    }

    canvas.restore();
}

void cPoints::drawPoint(Canvas& canvas, int posX, int posY, int height, bool topMark,
                        bool markSide)
{
    canvas.line(posX, posY + (topMark ? -8 : 0), posX, posY + height + (topMark ? 0 : 8));

    // znaczek loop: a LINE_STRIP of three vertices
    const int16_t x0 = posX + (markSide ? 1 : -1), y0 = posY + (topMark ? -8 : height + 2);
    const int16_t x1 = posX + (markSide ? 5 : -5), y1 = posY + (topMark ? -5 : height + 5);
    const int16_t x2 = posX + (markSide ? 1 : -1), y2 = posY + (topMark ? -2 : height + 8);
    canvas.line(x0, y0, x1, y1);
    canvas.line(x1, y1, x2, y2);
}
