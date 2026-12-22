#include <stddef.h>
#include "FT812.h"
#include "lineIndicatorControl.h"

cLineIndicator::cLineIndicator(strControlProperties* properties)
  : cProgressCursor(properties)
{
    lineIndicatorSelection = (strLineIndicatorSelection*)properties->data;
}

cLineIndicator::~cLineIndicator()
{
}

void cLineIndicator::draw(Canvas& canvas)
{
    if (lineIndicatorSelection != NULL)
    {
        if ((lineIndicatorSelection->start <= width) && (lineIndicatorSelection->end <= width))
        {
            canvas.setColor(colors[1]);
            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOne);
            canvas.setLineWidth(16);
            canvas.rect(lineIndicatorSelection->start, posY,
                        lineIndicatorSelection->end, posY + height - 2);
            canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
        }
    }

    if (value >= 0 && value <= width)
    {
        canvas.setColor(colors[0]);
        canvas.line(posX + value, posY, posX + value, posY + height);
    }
}

void cLineIndicator::setData(void* data)
{
    lineIndicatorSelection = (strLineIndicatorSelection*)data;
}
