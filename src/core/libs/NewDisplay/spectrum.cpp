#include <stddef.h>
#include <inttypes.h>
#include "Canvas.h"

#include "display.h"
#include "polyassert.h"
#include "spectrumControl.h"

cSpectrum::cSpectrum(strControlProperties* properties)
    : cDisplayControl(controlIdSpectrum, 1),
      ramPartSize()
{
    colorsCount = 2;
    colors = display.getTheme().waveformColors;

    refreshStep = 0;

    if (properties == NULL)
    {
        posX = 0;
        posY = 0;
        width = 0;
        height = 0;
        spectrum = NULL;
        this->style = 0;
        return;
    }

    colors = (properties->colors == NULL) ? colors : properties->colors;

    spectrum = (strTrackerSpectrum*)properties->data;
    posX = properties->x;
    posY = properties->y;
    width = properties->w;
    height = properties->h;

    setStyle(properties->style);
}

cSpectrum::~cSpectrum()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cSpectrum::setStyle(uint32_t style)
{
    this->style = style;
}

void cSpectrum::setText(const char* text)
{
}

void cSpectrum::setValue(int value)
{
    this->value = value;
}

void cSpectrum::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cSpectrum::setData(void* data)
{
    spectrum = (strTrackerSpectrum*)data;

    width = spectrum->width;
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
namespace
{
int pointsFor(strTrackerSpectrum::PointsLimit limit)
{
    if (limit == strTrackerSpectrum::k600)
        return 600;
    if (limit == strTrackerSpectrum::k300)
        return 300;
    if (limit == strTrackerSpectrum::k200)
        return 200;
    return 0;
}

// The FT812's LINE_STRIP: each vertex joined to the last one given.
class LineStrip
{
  public:
    explicit LineStrip(Canvas& c) : canvas(c), started(false), lastX(0), lastY(0) {}

    void vertex(int16_t x, int16_t y)
    {
        if (started)
        {
            canvas.line(lastX, lastY, x, y);
        }
        started = true;
        lastX = x;
        lastY = y;
    }

  private:
    Canvas& canvas;
    bool started;
    int16_t lastX, lastY;
};
} // namespace

void cSpectrum::draw(Canvas& canvas)
{
    canvas.setColor(colors[0]);
    canvas.setLineWidth(16);

    uint16_t center = posY + height / 2;

    float yNormalizationCoeff = (float)height / (float)(MAX_16BIT / 300);

    if (spectrum == NULL)
    {
        canvas.line(posX, center, posX + width - 1, center);
    }
    else if (spectrum->spectrumType == 1)
    {
        // srodek
        canvas.setColor(colors[1]);
        canvas.setLineWidth(8);
        canvas.line(posX, center, posX + width - 1, center);

        // jedna lamana linia
        canvas.setColor(colors[0]);
        canvas.setLineWidth(8);
        LineStrip strip(canvas);

        int16_t sample_y = 0;
        int16_t next_sample_y = 0;

        int pointsLimit = pointsFor(spectrum->pointsLimit);

        float limitToWidthCoeff = (float)width / (float)pointsLimit;
        float idx = 0.0f;

        for (uint16_t i = 0; i < pointsLimit; i++)
        {
            int sampleIdx = (int)idx;

            if (spectrum->upperData[sampleIdx] > 0)
            {
                sample_y = center - spectrum->upperData[sampleIdx] * yNormalizationCoeff;
            }
            else if (spectrum->lowerData[sampleIdx] < 0)
            {
                sample_y = center - spectrum->lowerData[sampleIdx] * yNormalizationCoeff;
            }
            else
            {
                sample_y = center;
            }

            idx += limitToWidthCoeff;

            int nextSampleIdx = (int)idx;

            if (nextSampleIdx < width - 1 && sampleIdx > 0)
            {
                if (spectrum->upperData[nextSampleIdx] > 0)
                {
                    next_sample_y =
                      center - spectrum->upperData[nextSampleIdx] * yNormalizationCoeff;
                }
                else if (spectrum->lowerData[nextSampleIdx] < 0)
                {
                    next_sample_y =
                      center - spectrum->lowerData[nextSampleIdx] * yNormalizationCoeff;
                }
                else
                {
                    next_sample_y = center;
                }
            }
            else
            {
                next_sample_y = sample_y + 1;
            }

            if (next_sample_y == sample_y)
            {
                continue; // omija powtorzenia takiej samej wartosci probki
            }

            assert(sampleIdx < width);
            strip.vertex(posX + sampleIdx, sample_y);
        }
    }
    else if (spectrum->spectrumType == 0)
    {
        int pointsLimit = pointsFor(spectrum->pointsLimit);

        float mult = (float)width / (float)pointsLimit;
        uint16_t length = width / mult;

        for (uint16_t i = 0; i < length; i++)
        {
            int idx = i * mult;
            assert(idx < width);
            // Converted to whole pixels as the vertex arguments were.
            const int16_t upper = center - spectrum->upperData[idx] * yNormalizationCoeff;
            const int16_t lower = center - spectrum->lowerData[idx] * yNormalizationCoeff;
            canvas.line(posX + idx, upper, posX + idx, lower);
        }
    }
    // spectrumType 3 (loading) draws nothing.
}
