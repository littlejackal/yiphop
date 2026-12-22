#include <inttypes.h>
#include "FT812.h"
#include "display.h"
#include "displayControls.h"
#include "songPlayerControl.h"
#include "canvasText.h"
#include "DisplayList.h"
#include <algorithm>
#include <string.h>

#define TOTAL_BLOCKS_WIDTH 486
#define BLOCKS_MARGIN      5
#define BLOCK_SPACING      4
#define BLOCK_HEIGHT       23

#define MAX_BLOCKS_VISIBLE   32
#define MAX_PATTERNS_VISIBLE 12

static uint16_t calcBlockWidth(int allTracksCount)
{
    if (allTracksCount <= 0)
    {
        return 0;
    }
    return ((TOTAL_BLOCKS_WIDTH - BLOCKS_MARGIN * 2) - ((allTracksCount - 1) * BLOCK_SPACING)) /
           allTracksCount;
}
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
cSongPlayer::cSongPlayer(strControlProperties* properties)
    : cDisplayControl(controlIdSongPlayer, 3),
      keyboardShift(0),
      textListPos(0),
      ramPartSize(),
      selectionCalcInit(0),
      listAnimationStep(0),
      animMode(-1),
      animDir(0)
{
    colorsCount = 10;
    colors = display.getTheme().songPlayerColors;
    autoRefresh = false;

    refreshStep = 0;
    listAnimationStep = 0;
    disableBar = 0;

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

    posX = properties->x;
    posY = properties->y;

    text = properties->text;
    value = properties->value;

    width = properties->w;
    height = properties->h;

    // padNames = (strPadNames*)properties->data;

    setStyle(properties->style);
}

cSongPlayer::~cSongPlayer()
{
}

//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
//--------------------------------------------------------------------------------
void cSongPlayer::setStyle(uint32_t style)
{
    this->style = style;

    textStyle = (style & controlStyleCenterX ? OPT_CENTERX : 0) |
                (style & controlStyleCenterY ? OPT_CENTERY : 0) |
                (style & controlStyleRightX ? OPT_RIGHTX : 0);

    int8_t textFont = FONT_INDEX_FROM_STYLE;
    textFont = (textFont >= 0) ? textFont : 0;
    font = &fonts[textFont];
}

void cSongPlayer::setText(const char* text)
{
    this->text = text;
}

void cSongPlayer::setValue(int value)
{
    if (value >= list->length)
    {
        if (list->length > 0)
        {
            listPosition = list->length - 1;
        }
        else
        {
            listPosition = 0;
        }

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

void cSongPlayer::setColors(const uint32_t* colors)
{
    this->colors = colors;
}

void cSongPlayer::setData(void* data)
{
    controlData = (player_data_t*)data;

    list = controlData->list;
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
void cSongPlayer::advance()
{
    // The list's scroll animation moves one step per refresh, here and not
    // in draw(), which may run more than once for one refresh.
    animMode = -1;
    if (list == NULL)
    {
        return;
    }

    // As update() did: CMD_NUMBER in controls built after this one still
    // sees this base.
    displayList::setBase((style & controlStyleHexNumbers) ? 16 : 10);

    const int16_t h_row = 27;

    if (list->start == listPosition)
    {
        listAnimationStep = 0;
        autoRefresh = false;
        return;
    }

    int8_t dir;         // kierunek przewijania: up = -1, down = 1
    int8_t mode;        // tryb przewijania: belka = 0, tekst = 1
    uint16_t diffrence; // skok belki/listy w pixelach przy jedym odsiwezeniu listy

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
        diffrence = 8;

    mode = 0;
    if (barPos == 0) // góra listy
    {
        mode = 0;
    }
    else if (barPos == 1) // druga pozycja
    {
        if (dir == 1 || list->start == 1)
            mode = 0;
        else
            mode = 1;
    }
    else if (barPos == list->linesCount - 2) // przedostatnia pozycja
    {
        if (dir == -1 || list->start == list->length - 2)
            mode = 0;
        else
            mode = 1;
    }
    else if (barPos == list->linesCount - 1) // ostatnia pozycja
    {
        if (dir == 1)
            mode = 1;
        else
            mode = 0;
    }

    if (mode == 0)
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
    else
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

            if (textListPos)
            {
                textListPos = textListPos - 1;
            }
        }
    }

    autoRefresh = true;
    animMode = mode;
    animDir = dir;
}

void cSongPlayer::draw(Canvas& canvas)
{
    // tlo listy
    if (style & controlStyleBackground)
    {
        canvas.setColor(colors[3]);
        canvas.setLineWidth(16);
        canvas.rect(posX, this->posY, posX + width, this->posY + this->height);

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

    canvas.setColor(colors[0]);
    drawText(canvas, 600, posY + 30, font->handle, textStyle | OPT_CENTERY | OPT_CENTERX,
             "Pattern");

    showList(canvas);

    drawTrackNames(canvas);

    if ((controlData->songData != NULL) && (controlData->normalPatternsBitmask != NULL) &&
        (controlData->midiPatternsBitmask != NULL))
    {
        fillBlocks(canvas);
    }

    drawProgressLine(canvas);
}

void cSongPlayer::drawRow(Canvas& canvas, int index, int row, int x, int y, int h, uint32_t base)
{
    canvas.setColor(colors[0]);
    drawNumber(canvas, x + 25, y + (row * h), font->handle, textStyle | OPT_CENTERY,
               *(list->data + index), base);
    if (list->names != NULL)
    {
        drawText(canvas, x + 55, y + (row * h), font->handle, textStyle | OPT_CENTERY,
                 *(list->names + index));
    }
    drawIcon(canvas, index, row, x, y, h);
}

void cSongPlayer::showList(Canvas& canvas)
{
    if (list == NULL)
    {
        return;
    }

    int16_t posY = this->posY + 62;
    int16_t width = 210;
    int16_t posX = (this->posX + this->width) - width;
    int16_t height = this->height - 30;

    int16_t x_pos = posX, y_pos, h_row = 27; // font->height+8;
    uint16_t w_bar = width - 6;              // szerokosc ramki
    uint16_t lines;

    if (list->length > list->linesCount)
    {
        w_bar = width - 13;
    }

    const uint32_t base = (style & controlStyleHexNumbers) ? 16 : 10;
    const int8_t mode = animMode;

    if (!disableBar)
    {
        x_pos = posX + 3;
        y_pos = posY + (barPos * h_row) + (mode == 0 ? listAnimationStep : 0);

        // ramka
        if (controlData->isListActive == 0)
        {
            canvas.setColor(colors[1]); // bialy - nie aktywny
        }
        else if (*controlData->isEditMode == 1)
        {
            canvas.setColor(colors[5]); // one_true_red
        }
        else
        {
            canvas.setColor(colors[9]);
        }

        canvas.setLineWidth(kRedFrameWidth);
        drawOutline(canvas, x_pos, y_pos, x_pos + w_bar, y_pos + h_row);
    }

    // lista tekstow
    x_pos = posX + 7;
    y_pos = posY + h_row / 2 + (mode == 1 ? ((-1 * h_row) - listAnimationStep) : 0);

    lines = std::max(list->length, textListPos) - textListPos;
    lines = std::min(lines, list->linesCount);

    canvas.save();
    canvas.setClip(posX, posY, w_bar, h_row * list->linesCount);

    if (mode == 1 && animDir == 1) // tekst porusza sie w gore (wartosci w dol)
    {
        y_pos += h_row;
        for (int8_t i = 0; i < lines; i++)
        {
            drawRow(canvas, i + textListPos, i, x_pos, y_pos, h_row, base);
        }
    }
    else if (mode == 1 && animDir == -1) // tekst porusza sie w dol (wartosci w gore)
    {
        int16_t table_offset = textListPos - 1;
        if (table_offset < 0)
            table_offset = 0;

        for (int8_t i = 0; i < (lines + 1); i++)
        {
            drawRow(canvas, i + table_offset, i, x_pos, y_pos, h_row, base);
        }
    }
    else
    {
        for (uint8_t i = 0; i < lines; i++)
        {
            drawRow(canvas, i + textListPos, i, x_pos, y_pos, h_row, base);
        }
    }

    canvas.restore();

    // pasek przewijania
    lines = std::max(list->length, textListPos) - textListPos;
    lines = std::min(lines, list->linesCount);
    if (list->length > list->linesCount || list->length > lines)
    {
        int16_t y_base = list->length + list->linesCount - lines;
        int16_t y_length = (height - 46) * std::min(list->linesCount, list->length) / y_base;
        y_pos = posY + 6 + (list->start * ((height - 46) - y_length)) / list->length;

        canvas.setColor(colors[6]);
        canvas.setLineWidth(kRedFrameWidth);
        canvas.rect(posX + (width - 6), posY + 4, posX + (width - 3), (posY + height) - 42);

        canvas.setColor(colors[2]);
        canvas.line(posX + (width - 5), y_pos, posX + (width - 5), y_pos + y_length);
        canvas.line(posX + (width - 4), y_pos, posX + (width - 4), y_pos + y_length);
    }
}

void cSongPlayer::drawIcon(Canvas& canvas, int pos, int row, int x, int y, int h)
{
    if (list->icon.useSpecialIcons)
    {
        if ((list->icon.iconPositionInList) == pos)
        {
            const strBitmap& icon = bitmaps[list->icon.iconNum];
            canvas.bitmap(x, y + ((row * h) - icon.height / 2 + 1), icon.address,
                          (Canvas::BitmapFormat)icon.format, icon.width, icon.height);
        }
    }
}

void cSongPlayer::drawTrackNames(Canvas& canvas)
{
    const int allTracksCount = controlData->normalTracksCount + controlData->midiTracksCount;
    if (allTracksCount <= 0 || !(style & controlStyleVerticalText))
    {
        return;
    }
    const uint16_t blockWidth = calcBlockWidth(allTracksCount);
    const strFont* nameFont = &fonts[4];

    for (int track = 0; track < allTracksCount; track++)
    {
        if (track < controlData->normalTracksCount
              ? controlData->normalTracksMute[track]
              : controlData->midiTracksMute[track - controlData->normalTracksCount])
        {
            canvas.setColor(colors[4]);
        }
        else
        {
            canvas.setColor(colors[0]);
        }

        int16_t x = posX + BLOCKS_MARGIN + ((blockWidth + BLOCK_SPACING) * track) +
                    (blockWidth / 2) - (nameFont->height / 2);
        int16_t y = posY + 42;
        const char* text =
          (track < controlData->normalTracksCount)
            ? controlData->normalTracksNames + (track * controlData->normalTracksNamesBuffLen)
            : controlData->midiTracksNames + ((track - controlData->normalTracksCount) *
                                              controlData->midiTracksNamesBuffLen);
        drawVerticalText(canvas, x, y, nameFont->handle, nameFont->data, nameFont->height, text,
                         strlen(text));
    }
}

void cSongPlayer::fillBlocks(Canvas& canvas)
{
    const int allTracksCount = controlData->normalTracksCount + controlData->midiTracksCount;
    if (allTracksCount <= 0)
    {
        return;
    }
    const uint16_t blockWidth = calcBlockWidth(allTracksCount);

    canvas.setLineWidth(kRedFrameWidth);

    int maxPatternsVisible =
      std::max(controlData->songLength, (uint8_t)textListPos) - (uint8_t)textListPos;
    maxPatternsVisible = std::min(maxPatternsVisible, MAX_PATTERNS_VISIBLE);

    selectionCalcInit = 0;

    for (int pattern = 0; pattern < maxPatternsVisible; pattern++)
    {
        uint16_t data =
          controlData->normalPatternsBitmask[controlData->songData[textListPos + pattern] - 1] |
          controlData->midiPatternsBitmask[controlData->songData[textListPos + pattern] - 1] << 8;
        uint16_t localY = posY + pattern * (BLOCK_HEIGHT + BLOCK_SPACING) + 64;

        for (int track = 0; track < allTracksCount; track++)
        {
            uint16_t localX = posX + BLOCKS_MARGIN + track * (blockWidth + BLOCK_SPACING);

            if (!(data & (1 << track)))
            {
                canvas.setColor(colors[8]);
                canvas.rect(localX, localY, localX + blockWidth, localY + BLOCK_HEIGHT);
            }
            else
            {
                if (track < controlData->normalTracksCount
                      ? controlData->normalTracksMute[track]
                      : controlData->midiTracksMute[track - controlData->normalTracksCount])
                {
                    canvas.setColor(colors[7]);
                }
                else
                {
                    canvas.setColor(colors[1]);
                }
                canvas.rect(localX, localY + 1, localX + blockWidth - 1, localY + BLOCK_HEIGHT - 1);
            }

            calculateSelection(
              pattern, track, localX, localY, localX + blockWidth, localY + BLOCK_HEIGHT);
        }
    }

    drawSelection(canvas);
}

void cSongPlayer::drawProgressLine(Canvas& canvas)
{
    const int allTracksCount = controlData->normalTracksCount + controlData->midiTracksCount;
    if (allTracksCount <= 0)
    {
        return;
    }
    const uint16_t blockWidth = calcBlockWidth(allTracksCount);

    if (controlData->progress.isPlaying)
    {
        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kZero);

        if (*controlData->isEditMode == 1)
        {
            canvas.setColor(colors[5]);
        }
        else
        {
            canvas.setColor(colors[9]);
        }

        canvas.setLineWidth(kRedFrameWidth);

        int16_t patternPosition = controlData->progress.currentSongPosition - textListPos;

        if ((patternPosition < MAX_PATTERNS_VISIBLE) && (patternPosition >= 0))
        {
            float positionInPattern =
              controlData->progress.positionInPattern *
                (BLOCK_HEIGHT / (float)controlData->progress.patternLength) +
              0.5f; // 0.5 for rounding

            uint16_t localX, localY, localWidth;
            localX = posX + BLOCKS_MARGIN;
            localWidth = (blockWidth + BLOCK_SPACING) * allTracksCount - BLOCK_SPACING;

            if (controlData->progress.trackPreview < allTracksCount)
            {
                localX += controlData->progress.trackPreview * (blockWidth + BLOCK_SPACING);
                localWidth = blockWidth;
            }

            localY = posY + patternPosition * (BLOCK_HEIGHT + BLOCK_SPACING) + 64;

            // VERTEX2F takes whole pixels here, as the float did when passed.
            const int16_t lineY = (int16_t)(localY + positionInPattern);
            canvas.line(localX, lineY, localX + localWidth, lineY);
        }

        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
    }
}

void cSongPlayer::calculateSelection(uint8_t pattern,
                                     uint8_t track,
                                     uint16_t x,
                                     uint16_t y,
                                     uint16_t x_end,
                                     uint16_t y_end)
{
    if (selectionCalcInit == 0)
    {
        xSelectionStart = UINT16_MAX;
        ySelectionStart = UINT16_MAX;
        xSelectionEnd = 0;
        ySelectionEnd = 0;

        selectionCalcInit = 1;
    }

    if (controlData->selection.isActive)
    {
        if ((textListPos + pattern) >= controlData->selection.startSongPosition)
        {
            uint8_t calculatedPattern = textListPos + pattern;
            uint8_t isSelected = 1;

            if (!(calculatedPattern >= controlData->selection.startSongPosition))
                isSelected = 0;
            if (!(calculatedPattern < (controlData->selection.startSongPosition +
                                       controlData->selection.patternSelectionLength)))
                isSelected = 0;
            if (!(track >= controlData->selection.startTrack))
                isSelected = 0;
            if (!(track < (controlData->selection.startTrack +
                           controlData->selection.trackSelectionLength)))
                isSelected = 0;

            if (isSelected)
            {
                if (x < xSelectionStart)
                {
                    xSelectionStart = x;
                }

                if (y < ySelectionStart)
                {
                    ySelectionStart = y;
                }

                if (x_end > xSelectionEnd)
                {
                    xSelectionEnd = x_end;
                }

                if (y_end > ySelectionEnd)
                {
                    ySelectionEnd = y_end;
                }
            }
        }
    }
}

void cSongPlayer::drawSelection(Canvas& canvas)
{
    if (xSelectionStart != UINT16_MAX && ySelectionStart != UINT16_MAX && xSelectionEnd != 0 &&
        ySelectionEnd != 0)
    {
        canvas.setBlend(Canvas::kSrcAlpha, Canvas::kOneMinusSrcAlpha);
        canvas.setColor(colors[5]);
        canvas.setLineWidth(kRedFrameWidth);
        drawOutline(canvas, xSelectionStart, ySelectionStart, xSelectionEnd, ySelectionEnd);
    }
}
