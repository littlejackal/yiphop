#include "Ft812Renderer.h"

#include <math.h>
#include <string.h>

namespace
{
// BEGIN primitives
const int kBitmaps = 1;
const int kPoints = 2;
const int kLines = 3;
const int kLineStrip = 4;
const int kEdgeStripR = 5;
const int kEdgeStripL = 6;
const int kEdgeStripA = 7;
const int kEdgeStripB = 8;
const int kRects = 9;

// Bitmap formats
const int kARGB1555 = 0;
const int kL1 = 1;
const int kL4 = 2;
const int kL8 = 3;
const int kARGB2 = 5;
const int kARGB4 = 6;
const int kRGB565 = 7;
const int kPaletted565 = 14;
const int kPaletted4444 = 15;
const int kPaletted8 = 16;
const int kL2 = 17;

int32_t signExtend(uint32_t value, int bits)
{
    uint32_t sign = 1u << (bits - 1);
    return (int32_t)((value ^ sign) - sign);
}

inline uint8_t mul8(uint32_t a, uint32_t b)
{
    // a * b / 255, rounded
    uint32_t t = a * b + 128;
    return (uint8_t)((t + (t >> 8)) >> 8);
}

inline float clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

inline float minf(float a, float b)
{
    return a < b ? a : b;
}

inline float maxf(float a, float b)
{
    return a > b ? a : b;
}

inline bool compare(int func, int a, int b)
{
    switch (func)
    {
        case 0: return false;   // NEVER
        case 1: return a < b;   // LESS
        case 2: return a <= b;  // LEQUAL
        case 3: return a > b;   // GREATER
        case 4: return a >= b;  // GEQUAL
        case 5: return a == b;  // EQUAL
        case 6: return a != b;  // NOTEQUAL
        default: return true;   // ALWAYS
    }
}

inline uint8_t stencilOp(int op, uint8_t value, uint8_t ref)
{
    switch (op)
    {
        case 0: return 0;                                  // ZERO
        case 2: return ref;                                // REPLACE
        case 3: return value == 255 ? 255 : value + 1;     // INCR
        case 4: return value == 0 ? 0 : value - 1;         // DECR
        case 5: return (uint8_t)~value;                    // INVERT
        default: return value;                             // KEEP
    }
}

inline uint32_t blendFactor(int f, uint32_t srcA, uint32_t dstA)
{
    switch (f)
    {
        case 0: return 0;           // ZERO
        case 1: return 255;         // ONE
        case 2: return srcA;        // SRC_ALPHA
        case 3: return dstA;        // DST_ALPHA
        case 4: return 255 - srcA;  // ONE_MINUS_SRC_ALPHA
        case 5: return 255 - dstA;  // ONE_MINUS_DST_ALPHA
        default: return 0;
    }
}

inline uint8_t blendChannel(uint32_t s, uint32_t d, uint32_t sf, uint32_t df)
{
    // (x + 127) / 255 without a divide (slow on MIPS); exact for every
    // x up to 2 * 255 * 255 + 127, checked exhaustively.
    uint32_t x = s * sf + d * df + 127;
    uint32_t v = (uint32_t)(((uint64_t)x * 0x808081u) >> 31);
    return (uint8_t)(v > 255 ? 255 : v);
}

// Distance from (px, py) to the segment (x0, y0)-(x1, y1).
float segmentDistance(float px, float py, float x0, float y0, float x1, float y1)
{
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len2 = dx * dx + dy * dy;
    float t = 0.0f;
    if (len2 > 0.0f)
    {
        t = clamp01(((px - x0) * dx + (py - y0) * dy) / len2);
    }
    float qx = x0 + t * dx - px;
    float qy = y0 + t * dy - py;
    return sqrtf(qx * qx + qy * qy);
}
} // namespace

Ft812Renderer::Ft812Renderer(const uint8_t* ramG_, uint32_t ramGSize_, int extraCols, int extraRows)
    : pixelWrites(0),
      ramG(ramG_),
      ramGSize(ramGSize_),
      width(kWidth + (extraCols > 0 ? extraCols : 0)),
      height(kHeight + (extraRows > 0 ? extraRows : 0)),
      limitX0(0),
      limitY0(0),
      clipCols(kWidth),
      clipRows(kHeight),
      measuring(false),
      measureX0(0),
      measureY0(0),
      measureX1(0),
      measureY1(0),
      frame(new uint32_t[(kWidth + (extraCols > 0 ? extraCols : 0)) * (kHeight + (extraRows > 0 ? extraRows : 0))]),
      ownFrame(frame),
      swapRB(false),
      stencilBuffer(new uint8_t[(kWidth + (extraCols > 0 ? extraCols : 0)) * (kHeight + (extraRows > 0 ? extraRows : 0))]),
      rowPending(new uint8_t[kHeight + (extraRows > 0 ? extraRows : 0)]),
      pendingX0(0),
      pendingX1(0),
      pendingY0(0),
      pendingY1(0),
      pendingColor(0),
      stackDepth(0),
      primitive(-1),
      lastX(0),
      lastY(0),
      haveLast(false),
      unknown(0),
      drawing(true)
{
    memset(frame, 0, width * height * sizeof(uint32_t));
    memset(stencilBuffer, 0, width * height);
    memset(rowPending, 0, height);
    memset(handles, 0, sizeof(handles));
    for (int i = 0; i < 32; i++)
    {
        handles[i].width = 512;
        handles[i].height = 512;
    }
    resetContext();
}

Ft812Renderer::~Ft812Renderer()
{
    delete[] ownFrame;
    delete[] stencilBuffer;
    delete[] rowPending;
}

bool Ft812Renderer::attachFrame(uint32_t* buffer, int stride, int rows)
{
    if (buffer == NULL || stride != width || rows < height)
        return false;
    flushPending();
    if (buffer != frame)
        memcpy(buffer, frame, (size_t)width * height * sizeof(uint32_t));
    frame = buffer;
    return true;
}

const uint32_t* Ft812Renderer::detachFrame()
{
    flushPending();
    if (frame != ownFrame)
        memcpy(ownFrame, frame, (size_t)width * height * sizeof(uint32_t));
    frame = ownFrame;
    return frame;
}

void Ft812Renderer::resetContext()
{
    memset(&ctx, 0, sizeof(ctx));
    ctx.r = ctx.g = ctx.b = ctx.a = 255;
    ctx.lineWidth = 16;
    ctx.pointSize = 16;
    ctx.scissorW = 2048;
    ctx.scissorH = 2048;
    ctx.blendSrc = 2; // SRC_ALPHA
    ctx.blendDst = 4; // ONE_MINUS_SRC_ALPHA
    ctx.alphaFunc = 7;
    ctx.stencilFunc = 7;
    ctx.stencilMask = 255;
    ctx.stencilFail = 1;
    ctx.stencilPass = 1;
    ctx.stencilWriteMask = 255;
    ctx.colorMask = 15;
    ctx.vertexFormat = 4;
    ctx.transA = 256;
    ctx.transE = 256;
}

void Ft812Renderer::render(const uint32_t* words, uint32_t count)
{
    drawing = true;
    limitX0 = 0;
    limitY0 = 0;
    clipCols = kWidth;
    clipRows = kHeight;
    execute(words, count);
}

void Ft812Renderer::renderExtra(const uint32_t* words, uint32_t count)
{
    drawing = true;
    limitX0 = 0;
    limitY0 = 0;
    clipCols = width;
    clipRows = height;
    execute(words, count);
    clipCols = kWidth;
    clipRows = kHeight;
}

void Ft812Renderer::track(const uint32_t* words, uint32_t count)
{
    drawing = false;
    execute(words, count);
    drawing = true;
}

void Ft812Renderer::execute(const uint32_t* words, uint32_t count, bool fresh)
{
    if (fresh)
    {
        resetContext();
        stackDepth = 0;
    }
    primitive = -1;
    haveLast = false;

    uint32_t callStack[4];
    int callDepth = 0;
    uint32_t pc = 0;
    // The chip's lists hold 2048 words; the host's own (renderExtra) may be
    // longer.
    uint32_t limit = clipRows > kHeight ? count : kDisplayListWords;
    // Guards against a list that jumps in circles.
    uint32_t budget = (limit > kDisplayListWords ? limit : kDisplayListWords) * 8;

    while (pc < count && pc < limit && budget-- > 0)
    {
        uint32_t w = words[pc++];
        uint32_t top2 = w >> 30;
        if (top2 == 1) // VERTEX2F
        {
            float scale = 1.0f / (float)(1 << ctx.vertexFormat);
            float x = (float)signExtend((w >> 15) & 0x7FFF, 15) * scale;
            float y = (float)signExtend(w & 0x7FFF, 15) * scale;
            if (drawing)
                vertex(x, y, ctx.handle, ctx.cell);
            continue;
        }
        if (top2 == 2) // VERTEX2II
        {
            if (drawing)
                vertex((float)((w >> 21) & 511), (float)((w >> 12) & 511), (w >> 7) & 31, w & 127);
            continue;
        }

        uint32_t op = w >> 24;
        switch (op)
        {
            case 0: // DISPLAY
                return;
            case 1: // BITMAP_SOURCE
                handles[ctx.handle].source = w & 0x3FFFFF;
                break;
            case 2: // CLEAR_COLOR_RGB
            {
                uint32_t c = inRgb(w);
                ctx.clearR = (c >> 16) & 255;
                ctx.clearG = (c >> 8) & 255;
                ctx.clearB = c & 255;
                break;
            }
            case 3: // TAG
                break;
            case 4: // COLOR_RGB
            {
                uint32_t c = inRgb(w);
                ctx.r = (c >> 16) & 255;
                ctx.g = (c >> 8) & 255;
                ctx.b = c & 255;
                break;
            }
            case 5: // BITMAP_HANDLE
                ctx.handle = w & 31;
                break;
            case 6: // CELL
                ctx.cell = w & 127;
                break;
            case 7: // BITMAP_LAYOUT
            {
                Handle& h = handles[ctx.handle];
                h.format = (w >> 19) & 31;
                h.stride = (h.stride & ~1023u) | ((w >> 9) & 1023);
                h.layoutHeight = (h.layoutHeight & ~511u) | (w & 511);
                break;
            }
            case 8: // BITMAP_SIZE
            {
                Handle& h = handles[ctx.handle];
                h.filter = (w >> 20) & 1;
                h.wrapX = (w >> 19) & 1;
                h.wrapY = (w >> 18) & 1;
                h.width = (h.width & ~511u) | ((w >> 9) & 511);
                h.height = (h.height & ~511u) | (w & 511);
                break;
            }
            case 9: // ALPHA_FUNC
                ctx.alphaFunc = (w >> 8) & 7;
                ctx.alphaRef = w & 255;
                break;
            case 10: // STENCIL_FUNC
                ctx.stencilFunc = (w >> 16) & 7;
                ctx.stencilRef = (w >> 8) & 255;
                ctx.stencilMask = w & 255;
                break;
            case 11: // BLEND_FUNC
                ctx.blendSrc = (w >> 3) & 7;
                ctx.blendDst = w & 7;
                break;
            case 12: // STENCIL_OP
                ctx.stencilFail = (w >> 3) & 7;
                ctx.stencilPass = w & 7;
                break;
            case 13: // POINT_SIZE
                ctx.pointSize = w & 8191;
                break;
            case 14: // LINE_WIDTH
                ctx.lineWidth = w & 4095;
                break;
            case 15: // CLEAR_COLOR_A
                ctx.clearA = w & 255;
                break;
            case 16: // COLOR_A
                ctx.a = w & 255;
                break;
            case 17: // CLEAR_STENCIL
                ctx.clearStencil = w & 255;
                break;
            case 18: // CLEAR_TAG
                break;
            case 19: // STENCIL_MASK
                ctx.stencilWriteMask = w & 255;
                break;
            case 20: // TAG_MASK
                break;
            case 21: ctx.transA = signExtend(w & 0x1FFFF, 17); break;
            case 22: ctx.transB = signExtend(w & 0x1FFFF, 17); break;
            case 23: ctx.transC = signExtend(w & 0xFFFFFF, 24); break;
            case 24: ctx.transD = signExtend(w & 0x1FFFF, 17); break;
            case 25: ctx.transE = signExtend(w & 0x1FFFF, 17); break;
            case 26: ctx.transF = signExtend(w & 0xFFFFFF, 24); break;
            case 27: // SCISSOR_XY
                ctx.scissorX = (w >> 11) & 2047;
                ctx.scissorY = w & 2047;
                break;
            case 28: // SCISSOR_SIZE
                ctx.scissorW = (w >> 12) & 4095;
                ctx.scissorH = w & 4095;
                break;
            case 29: // CALL
                if (callDepth < 4)
                {
                    callStack[callDepth++] = pc;
                    pc = w & 0xFFFF;
                }
                break;
            case 30: // JUMP
                pc = w & 0xFFFF;
                break;
            case 31: // BEGIN
                primitive = w & 15;
                haveLast = false;
                break;
            case 32: // COLOR_MASK
                ctx.colorMask = w & 15;
                break;
            case 33: // END
                primitive = -1;
                haveLast = false;
                break;
            case 34: // SAVE_CONTEXT
                if (stackDepth < 4)
                {
                    stack[stackDepth++] = ctx;
                }
                break;
            case 35: // RESTORE_CONTEXT
                if (stackDepth > 0)
                {
                    ctx = stack[--stackDepth];
                }
                break;
            case 36: // RETURN
                if (callDepth > 0)
                {
                    pc = callStack[--callDepth];
                }
                break;
            case 37: // MACRO: the macro registers are not used by the firmware
                break;
            case 38: // CLEAR
                if (drawing)
                    clear((w >> 2) & 1, (w >> 1) & 1);
                break;
            case 39: // VERTEX_FORMAT
                ctx.vertexFormat = w & 7;
                break;
            case 40: // BITMAP_LAYOUT_H
            {
                Handle& h = handles[ctx.handle];
                h.stride = (h.stride & 1023) | (((w >> 2) & 3) << 10);
                h.layoutHeight = (h.layoutHeight & 511) | ((w & 3) << 9);
                break;
            }
            case 41: // BITMAP_SIZE_H
            {
                Handle& h = handles[ctx.handle];
                h.width = (h.width & 511) | (((w >> 2) & 3) << 9);
                h.height = (h.height & 511) | ((w & 3) << 9);
                break;
            }
            case 42: // PALETTE_SOURCE
                ctx.paletteSource = w & 0x3FFFFF;
                break;
            case 43: // VERTEX_TRANSLATE_X
                ctx.translateX = signExtend(w & 0x1FFFF, 17);
                break;
            case 44: // VERTEX_TRANSLATE_Y
                ctx.translateY = signExtend(w & 0x1FFFF, 17);
                break;
            case 45: // NOP
                break;
            default:
                unknown++;
                break;
        }
    }
}

void Ft812Renderer::clear(bool color, bool stencil)
{
    int x0 = 0, y0 = 0, x1 = clipCols, y1 = clipRows;
    if (!clipBox(x0, y0, x1, y1))
    {
        return;
    }
    uint32_t c = ((uint32_t)ctx.clearA << 24) | ((uint32_t)ctx.clearR << 16) |
                 ((uint32_t)ctx.clearG << 8) | ctx.clearB;
    if (color)
    {
        pixelWrites += (uint64_t)(x1 - x0) * (uint64_t)(y1 - y0);
    }
    uint32_t keep = 0;
    if (!(ctx.colorMask & 8)) keep |= 0x00FF0000;
    if (!(ctx.colorMask & 4)) keep |= 0x0000FF00;
    if (!(ctx.colorMask & 2)) keep |= 0x000000FF;
    if (!(ctx.colorMask & 1)) keep |= 0xFF000000;
    if (keep == 0 || !color)
    {
        // Whole rows: no per-pixel masking. The colour is filled later
        // (rowPending), after any clear still pending.
        if (color)
        {
            flushPending();
            pendingX0 = x0;
            pendingX1 = x1;
            pendingY0 = y0;
            pendingY1 = y1;
            pendingColor = c;
            memset(rowPending + y0, 1, (size_t)(y1 - y0));
        }
        if (stencil)
            for (int y = y0; y < y1; y++)
                memset(stencilBuffer + y * width + x0, ctx.clearStencil, (size_t)(x1 - x0));
        return;
    }
    flushPending();
    for (int y = y0; y < y1; y++)
    {
        for (int x = x0; x < x1; x++)
        {
            int i = y * width + x;
            if (color)
            {
                frame[i] = (frame[i] & keep) | (c & ~keep);
            }
            if (stencil)
            {
                stencilBuffer[i] = ctx.clearStencil;
            }
        }
    }
}

void Ft812Renderer::fillPendingRow(int y)
{
    uint32_t* p = frame + y * width + pendingX0;
    for (int x = pendingX0; x < pendingX1; x++)
        *p++ = pendingColor;
    rowPending[y] = 0;
}

// Const so pixels() can call it: it only completes a clear already made.
void Ft812Renderer::flushPending() const
{
    Ft812Renderer* self = const_cast<Ft812Renderer*>(this);
    for (int y = pendingY0; y < pendingY1; y++)
        if (rowPending[y])
            self->fillPendingRow(y);
    self->pendingY0 = self->pendingY1 = 0;
}

// Clips the half-open box [x0, x1) x [y0, y1) to the limit and the scissor.
bool Ft812Renderer::clipBox(int& x0, int& y0, int& x1, int& y1)
{
    int sx1 = ctx.scissorX + ctx.scissorW;
    int sy1 = ctx.scissorY + ctx.scissorH;
    if (x0 < ctx.scissorX) x0 = ctx.scissorX;
    if (y0 < ctx.scissorY) y0 = ctx.scissorY;
    if (x1 > sx1) x1 = sx1;
    if (y1 > sy1) y1 = sy1;
    if (x0 < limitX0) x0 = limitX0;
    if (y0 < limitY0) y0 = limitY0;
    if (x1 > clipCols) x1 = clipCols;
    if (y1 > clipRows) y1 = clipRows;
    if (x0 >= x1 || y0 >= y1)
        return false;
    if (measuring)
    {
        if (measureX0 >= measureX1)
        {
            measureX0 = x0; measureY0 = y0; measureX1 = x1; measureY1 = y1;
        }
        else
        {
            if (x0 < measureX0) measureX0 = x0;
            if (y0 < measureY0) measureY0 = y0;
            if (x1 > measureX1) measureX1 = x1;
            if (y1 > measureY1) measureY1 = y1;
        }
        return false;
    }
    return true;
}

void Ft812Renderer::vertex(float x, float y, int handle, int cell)
{
    x += (float)ctx.translateX / 16.0f;
    y += (float)ctx.translateY / 16.0f;

    switch (primitive)
    {
        case kBitmaps:
            drawBitmap((int)floorf(x), (int)floorf(y), handle, cell);
            break;
        case kPoints:
            drawPoint(x, y);
            break;
        case kLines:
        case kRects:
            if (haveLast)
            {
                if (primitive == kLines)
                    drawLine(lastX, lastY, x, y);
                else
                    drawRect(lastX, lastY, x, y);
                haveLast = false;
                return;
            }
            break;
        case kLineStrip:
            if (haveLast)
                drawLine(lastX, lastY, x, y);
            break;
        case kEdgeStripR:
        case kEdgeStripL:
        case kEdgeStripA:
        case kEdgeStripB:
            if (haveLast)
                drawEdge(lastX, lastY, x, y);
            break;
        default:
            break;
    }
    lastX = x;
    lastY = y;
    haveLast = true;
}

void Ft812Renderer::plot(int x, int y, uint8_t sr, uint8_t sg, uint8_t sb, uint8_t sa)
{
    if (rowPending[y])
        fillPendingRow(y);
    int i = y * width + x;
    pixelWrites++;

    if (ctx.alphaFunc != 7 && !compare(ctx.alphaFunc, sa, ctx.alphaRef))
    {
        return;
    }

    // Stencil ALWAYS with KEEP (or nothing writable) changes nothing: skip it.
    if (!(ctx.stencilFunc == 7 && (ctx.stencilPass == 1 || ctx.stencilWriteMask == 0)))
    {
        uint8_t st = stencilBuffer[i];
        bool pass = compare(ctx.stencilFunc, ctx.stencilRef & ctx.stencilMask, st & ctx.stencilMask);
        uint8_t ns = stencilOp(pass ? ctx.stencilPass : ctx.stencilFail, st, ctx.stencilRef);
        stencilBuffer[i] = (uint8_t)((st & ~ctx.stencilWriteMask) | (ns & ctx.stencilWriteMask));
        if (!pass)
        {
            return;
        }
    }

    // The usual blend (SRC_ALPHA, ONE_MINUS_SRC_ALPHA) with all channels
    // written: transparent leaves the pixel as it is and opaque replaces it,
    // exactly what the general sums give.
    if (ctx.blendSrc == 2 && ctx.blendDst == 4 && ctx.colorMask == 15)
    {
        if (sa == 0)
            return;
        if (sa == 255)
        {
            frame[i] = 0xFF000000u | ((uint32_t)sr << 16) | ((uint32_t)sg << 8) | sb;
            return;
        }
    }

    uint32_t d = frame[i];
    uint32_t da = d >> 24, dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
    uint32_t sf = blendFactor(ctx.blendSrc, sa, da);
    uint32_t df = blendFactor(ctx.blendDst, sa, da);
    uint32_t r = (ctx.colorMask & 8) ? blendChannel(sr, dr, sf, df) : dr;
    uint32_t g = (ctx.colorMask & 4) ? blendChannel(sg, dg, sf, df) : dg;
    uint32_t b = (ctx.colorMask & 2) ? blendChannel(sb, db, sf, df) : db;
    uint32_t a = (ctx.colorMask & 1) ? blendChannel(sa, da, sf, df) : da;
    frame[i] = (a << 24) | (r << 16) | (g << 8) | b;
}

// The state almost everything draws with: no alpha or stencil test (and no
// stencil writes), SRC_ALPHA / ONE_MINUS_SRC_ALPHA blending, all channels.
bool Ft812Renderer::plainState() const
{
    return ctx.alphaFunc == 7 && ctx.stencilFunc == 7 &&
           (ctx.stencilPass == 1 || ctx.stencilWriteMask == 0) && ctx.blendSrc == 2 &&
           ctx.blendDst == 4 && ctx.colorMask == 15;
}

// plot() for n pixels from (x, y) in plainState(), with the same sums.
void Ft812Renderer::fillSpan(int x, int y, int n, uint8_t sr, uint8_t sg, uint8_t sb, uint8_t sa)
{
    uint32_t* p = frame + y * width + x;
    pixelWrites += n;
    if (sa == 0)
        return;
    if (rowPending[y])
    {
        if (sa == 255 && n > 0)
        {
            // The span replaces what is under it: clear only around it.
            uint32_t* row = frame + y * width;
            int left = x < pendingX1 ? x : pendingX1;
            for (int i = pendingX0; i < left; i++)
                row[i] = pendingColor;
            int right = x + n > pendingX0 ? x + n : pendingX0;
            for (int i = right; i < pendingX1; i++)
                row[i] = pendingColor;
            rowPending[y] = 0;
        }
        else
        {
            fillPendingRow(y);
        }
    }
    if (sa == 255)
    {
        uint32_t c = 0xFF000000u | ((uint32_t)sr << 16) | ((uint32_t)sg << 8) | sb;
        for (int i = 0; i < n; i++)
            p[i] = c;
        return;
    }
    uint32_t sf = sa, df = 255 - sa;
    for (int i = 0; i < n; i++)
    {
        uint32_t d = p[i];
        uint32_t a = blendChannel(sa, d >> 24, sf, df);
        uint32_t r = blendChannel(sr, (d >> 16) & 255, sf, df);
        uint32_t g = blendChannel(sg, (d >> 8) & 255, sf, df);
        uint32_t b = blendChannel(sb, d & 255, sf, df);
        p[i] = (a << 24) | (r << 16) | (g << 8) | b;
    }
}

void Ft812Renderer::plotCoverage(int x, int y, float coverage)
{
    if (coverage <= 0.0f)
    {
        return;
    }
    uint8_t a = ctx.a;
    if (coverage < 1.0f)
    {
        a = (uint8_t)(a * coverage + 0.5f);
    }
    plot(x, y, ctx.r, ctx.g, ctx.b, a);
}

// Points, lines and rectangle corners: a pixel is covered by how far its
// centre lies inside the shape, over a one-pixel ramp. Vertices address pixel
// centres, and a width or size of one pixel draws exactly one pixel.
void Ft812Renderer::drawPoint(float x, float y)
{
    float r = maxf((float)ctx.pointSize / 16.0f - 0.5f, 0.5f);
    float cx = x + 0.5f, cy = y + 0.5f;
    int x0 = (int)floorf(cx - r - 1), y0 = (int)floorf(cy - r - 1);
    int x1 = (int)ceilf(cx + r + 1), y1 = (int)ceilf(cy + r + 1);
    if (!clipBox(x0, y0, x1, y1))
        return;
    for (int py = y0; py < y1; py++)
    {
        for (int px = x0; px < x1; px++)
        {
            float dx = px + 0.5f - cx, dy = py + 0.5f - cy;
            plotCoverage(px, py, clamp01(r - sqrtf(dx * dx + dy * dy) + 0.5f));
        }
    }
}

void Ft812Renderer::drawLine(float ax, float ay, float bx, float by)
{
    float r = maxf((float)ctx.lineWidth / 16.0f - 0.5f, 0.5f);
    ax += 0.5f; ay += 0.5f; bx += 0.5f; by += 0.5f;
    int x0 = (int)floorf(minf(ax, bx) - r - 1), y0 = (int)floorf(minf(ay, by) - r - 1);
    int x1 = (int)ceilf(maxf(ax, bx) + r + 1), y1 = (int)ceilf(maxf(ay, by) + r + 1);
    if (!clipBox(x0, y0, x1, y1))
        return;
    for (int py = y0; py < y1; py++)
    {
        for (int px = x0; px < x1; px++)
        {
            float d = segmentDistance(px + 0.5f, py + 0.5f, ax, ay, bx, by);
            plotCoverage(px, py, clamp01(r - d + 0.5f));
        }
    }
}

void Ft812Renderer::drawRect(float ax, float ay, float bx, float by)
{
    float r = maxf((float)ctx.lineWidth / 16.0f - 0.5f, 0.5f);
    float ix0 = minf(ax, bx) + 0.5f, iy0 = minf(ay, by) + 0.5f;
    float ix1 = maxf(ax, bx) + 0.5f, iy1 = maxf(ay, by) + 0.5f;
    int x0 = (int)floorf(ix0 - r - 1), y0 = (int)floorf(iy0 - r - 1);
    int x1 = (int)ceilf(ix1 + r + 1), y1 = (int)ceilf(iy1 + r + 1);
    if (!clipBox(x0, y0, x1, y1))
        return;
    for (int py = y0; py < y1; py++)
    {
        float cy = py + 0.5f;
        float dy = cy < iy0 ? iy0 - cy : (cy > iy1 ? cy - iy1 : 0.0f);
        // No pixel of the row is nearer than dy, and the coverage only falls
        // with distance (the float sums too): if the nearest gets none, skip.
        if (clamp01(r - dy + 0.5f) <= 0.0f)
            continue;
        for (int px = x0; px < x1; px++)
        {
            float cx = px + 0.5f;
            float dx = cx < ix0 ? ix0 - cx : (cx > ix1 ? cx - ix1 : 0.0f);
            if (dx == 0.0f && dy == 0.0f)
            {
                // Inside: coverage is 1 (r >= 0.5). Plot the run up to the
                // right edge without the per-pixel float work: the last
                // column with px + 0.5 <= ix1 (exact in floats this small).
                int end = (int)floorf(ix1 - 0.5f) + 1;
                if (end > x1)
                    end = x1;
                if (end <= px)
                    end = px + 1;
                if (plainState())
                {
                    fillSpan(px, py, end - px, ctx.r, ctx.g, ctx.b, ctx.a);
                    px = end;
                }
                for (; px < end; px++)
                    plot(px, py, ctx.r, ctx.g, ctx.b, ctx.a);
                px--;
                continue;
            }
            float d = (dx == 0.0f) ? dy : (dy == 0.0f ? dx : sqrtf(dx * dx + dy * dy));
            plotCoverage(px, py, clamp01(r - d + 0.5f));
        }
    }
}

// Edge strips fill from each segment to one side of the screen.
void Ft812Renderer::drawEdge(float ax, float ay, float bx, float by)
{
    ax += 0.5f; ay += 0.5f; bx += 0.5f; by += 0.5f;
    bool horizontal = (primitive == kEdgeStripR || primitive == kEdgeStripL);
    if (horizontal)
    {
        // rows between the segment's ends; fill right (R) or left (L) of it
        float ylo = minf(ay, by), yhi = maxf(ay, by);
        int y0 = (int)floorf(ylo), y1 = (int)ceilf(yhi);
        int x0 = 0, x1 = clipCols;
        if (!clipBox(x0, y0, x1, y1))
            return;
        for (int py = y0; py < y1; py++)
        {
            float cy = py + 0.5f;
            if (cy < ylo || cy >= yhi)
                continue;
            float t = (by != ay) ? (cy - ay) / (by - ay) : 0.0f;
            float ex = ax + t * (bx - ax);
            for (int px = x0; px < x1; px++)
            {
                float cx = px + 0.5f;
                float c = (primitive == kEdgeStripR) ? cx - ex + 0.5f : ex - cx + 0.5f;
                plotCoverage(px, py, clamp01(c));
            }
        }
    }
    else
    {
        // columns between the segment's ends; fill above (A) or below (B)
        float xlo = minf(ax, bx), xhi = maxf(ax, bx);
        int x0 = (int)floorf(xlo), x1 = (int)ceilf(xhi);
        int y0 = 0, y1 = clipRows;
        if (!clipBox(x0, y0, x1, y1))
            return;
        for (int px = x0; px < x1; px++)
        {
            float cx = px + 0.5f;
            if (cx < xlo || cx >= xhi)
                continue;
            float t = (bx != ax) ? (cx - ax) / (bx - ax) : 0.0f;
            float ey = ay + t * (by - ay);
            for (int py = y0; py < y1; py++)
            {
                float cy = py + 0.5f;
                float c = (primitive == kEdgeStripB) ? cy - ey + 0.5f : ey - cy + 0.5f;
                plotCoverage(px, py, clamp01(c));
            }
        }
    }
}

bool Ft812Renderer::texel(const Handle& h,
                          uint32_t base,
                          int u,
                          int v,
                          uint8_t& r,
                          uint8_t& g,
                          uint8_t& b,
                          uint8_t& a) const
{
    // RAM_G addresses wrap at 22 bits, as on the chip: fonts point their
    // source below their first glyph, which can wrap below address 0.
    uint32_t row = base + (uint32_t)v * h.stride;
    r = g = b = 255;
    switch (h.format)
    {
        case kL1:
        {
            uint32_t addr = (row + (u >> 3)) & 0x3FFFFF;
            if (addr >= ramGSize) return false;
            a = ((ramG[addr] >> (7 - (u & 7))) & 1) ? 255 : 0;
            return true;
        }
        case kL2:
        {
            uint32_t addr = (row + (u >> 2)) & 0x3FFFFF;
            if (addr >= ramGSize) return false;
            a = (uint8_t)(((ramG[addr] >> (6 - 2 * (u & 3))) & 3) * 85);
            return true;
        }
        case kL4:
        {
            uint32_t addr = (row + (u >> 1)) & 0x3FFFFF;
            if (addr >= ramGSize) return false;
            uint8_t n = (u & 1) ? (ramG[addr] & 15) : (ramG[addr] >> 4);
            a = (uint8_t)(n * 17);
            return true;
        }
        case kL8:
        {
            uint32_t addr = (row + u) & 0x3FFFFF;
            if (addr >= ramGSize) return false;
            a = ramG[addr];
            return true;
        }
        case kARGB2:
        {
            uint32_t addr = (row + u) & 0x3FFFFF;
            if (addr >= ramGSize) return false;
            uint8_t p = ramG[addr];
            a = (uint8_t)(((p >> 6) & 3) * 85);
            r = (uint8_t)(((p >> 4) & 3) * 85);
            g = (uint8_t)(((p >> 2) & 3) * 85);
            b = (uint8_t)((p & 3) * 85);
            return true;
        }
        case kRGB565:
        case kARGB1555:
        case kARGB4:
        {
            uint32_t addr = (row + 2 * (uint32_t)u) & 0x3FFFFF;
            if (addr + 1 >= ramGSize) return false;
            uint32_t p = ramG[addr] | (ramG[addr + 1] << 8);
            if (h.format == kRGB565)
            {
                r = (uint8_t)(((p >> 11) & 31) * 255 / 31);
                g = (uint8_t)(((p >> 5) & 63) * 255 / 63);
                b = (uint8_t)((p & 31) * 255 / 31);
                a = 255;
            }
            else if (h.format == kARGB1555)
            {
                a = (p & 0x8000) ? 255 : 0;
                r = (uint8_t)(((p >> 10) & 31) * 255 / 31);
                g = (uint8_t)(((p >> 5) & 31) * 255 / 31);
                b = (uint8_t)((p & 31) * 255 / 31);
            }
            else
            {
                a = (uint8_t)(((p >> 12) & 15) * 17);
                r = (uint8_t)(((p >> 8) & 15) * 17);
                g = (uint8_t)(((p >> 4) & 15) * 17);
                b = (uint8_t)((p & 15) * 17);
            }
            return true;
        }
        case kPaletted8:
        case kPaletted565:
        case kPaletted4444:
        {
            uint32_t addr = (row + u) & 0x3FFFFF;
            if (addr >= ramGSize) return false;
            uint32_t index = ramG[addr];
            if (h.format == kPaletted8)
            {
                uint32_t pa = ctx.paletteSource + index * 4;
                if (pa + 3 >= ramGSize) return false;
                b = ramG[pa];
                g = ramG[pa + 1];
                r = ramG[pa + 2];
                a = ramG[pa + 3];
            }
            else
            {
                uint32_t pa = ctx.paletteSource + index * 2;
                if (pa + 1 >= ramGSize) return false;
                uint32_t p = ramG[pa] | (ramG[pa + 1] << 8);
                if (h.format == kPaletted565)
                {
                    r = (uint8_t)(((p >> 11) & 31) * 255 / 31);
                    g = (uint8_t)(((p >> 5) & 63) * 255 / 63);
                    b = (uint8_t)((p & 31) * 255 / 31);
                    a = 255;
                }
                else
                {
                    a = (uint8_t)(((p >> 12) & 15) * 17);
                    r = (uint8_t)(((p >> 8) & 15) * 17);
                    g = (uint8_t)(((p >> 4) & 15) * 17);
                    b = (uint8_t)((p & 15) * 17);
                }
            }
            return true;
        }
        default:
            return false;
    }
}

// The blended results of the last L4 text drawn over one destination
// colour: glyph edges are partly transparent and mostly sit on the same
// background, so the same 16 blends recur. The result depends only on the
// key (colour, alpha, destination, texel), so the cache is exact. Main
// thread only, like all drawing.
struct LumL4Cache
{
    uint32_t color; // opaque source colour
    uint32_t sa;    // source alpha
    uint32_t dest;  // destination pixel the entries are for
    uint32_t valid; // bit n: out[n] holds texel value n's result
    uint32_t out[16];
};
static LumL4Cache lumL4Cache = { 0, 0, 0, 0, { 0 } };

// lumBlend for one L4 texel (0..15), through lumL4Cache.
static inline uint32_t lumBlendL4(uint32_t* out, int i, uint32_t texel, uint32_t sa,
                                  uint32_t sr, uint32_t sg, uint32_t sb, uint32_t opaque)
{
    if (texel == 0)
        return 0;
    uint32_t a = texel * 17;
    uint32_t pa = sa == 255 ? a : mul8(a, sa);
    if (pa == 0)
        return 1;
    if (pa == 255)
    {
        out[i] = opaque;
        return 1;
    }
    uint32_t d = out[i];
    LumL4Cache& c = lumL4Cache;
    if (d != c.dest)
    {
        c.dest = d;
        c.valid = 0;
    }
    else if (c.valid & (1u << texel))
    {
        out[i] = c.out[texel];
        return 1;
    }
    uint32_t df = 255 - pa;
    uint32_t ra = blendChannel(pa, d >> 24, pa, df);
    uint32_t rr = blendChannel(sr, (d >> 16) & 255, pa, df);
    uint32_t rg = blendChannel(sg, (d >> 8) & 255, pa, df);
    uint32_t rb = blendChannel(sb, d & 255, pa, df);
    uint32_t v = (ra << 24) | (rr << 16) | (rg << 8) | rb;
    c.out[texel] = v;
    c.valid |= 1u << texel;
    out[i] = v;
    return 1;
}

// One row of an untransformed luminance bitmap in plainState(): what plot()
// does per pixel, with the state checks and the texel format hoisted out.
// kShift is log2 of texels per byte (3 for L1 ... 0 for L8). Returns the
// pixels written, as plot() would count them.
template <int kShift>
static uint32_t lumRowPlain(uint32_t* out, int n, int u, int layoutW, bool wrapX,
                            const uint8_t* ram, uint32_t ramSize, uint32_t row,
                            uint32_t sr, uint32_t sg, uint32_t sb, uint32_t sa)
{
    uint32_t writes = 0;
    uint32_t opaque = 0xFF000000u | (sr << 16) | (sg << 8) | sb;
    // The usual case: no wrapping and the whole row's bytes inside RAM_G
    // without the 22-bit wrap, so the texels can be read straight through.
    if (!wrapX && n > 0 && u >= 0 && u + n <= layoutW)
    {
        uint32_t first = row + ((uint32_t)u >> kShift);
        uint32_t last = row + ((uint32_t)(u + n - 1) >> kShift);
        if (last < 0x400000 && last < ramSize && first <= last)
        {
            const uint8_t* src = ram + first;
            int sub = u & ((1 << kShift) - 1); // texel within the first byte
            if (kShift == 1)
            {
                // L4 (most text): a byte at a time, two texels, skipping
                // empty bytes (most of a glyph's).
                if (lumL4Cache.color != opaque || lumL4Cache.sa != sa)
                {
                    lumL4Cache.color = opaque;
                    lumL4Cache.sa = sa;
                    lumL4Cache.valid = 0;
                }
                int i = 0;
                if (sub)
                {
                    writes += lumBlendL4(out, 0, *src++ & 15, sa, sr, sg, sb, opaque);
                    i = 1;
                }
                for (; i + 1 < n; i += 2)
                {
                    uint32_t byte = *src++;
                    if (byte == 0)
                        continue;
                    writes += lumBlendL4(out, i, byte >> 4, sa, sr, sg, sb, opaque);
                    writes += lumBlendL4(out, i + 1, byte & 15, sa, sr, sg, sb, opaque);
                }
                if (i < n)
                    writes += lumBlendL4(out, i, *src >> 4, sa, sr, sg, sb, opaque);
                return writes;
            }
            uint32_t byte = *src;
            for (int i = 0; i < n; i++)
            {
                uint32_t a;
                if (kShift == 3)
                    a = ((byte >> (7 - sub)) & 1) ? 255 : 0;
                else if (kShift == 2)
                    a = ((byte >> (6 - 2 * sub)) & 3) * 85;
                else if (kShift == 1)
                    a = (sub ? (byte & 15) : (byte >> 4)) * 17;
                else
                    a = byte;
                if (++sub == (1 << kShift))
                {
                    sub = 0;
                    if (i + 1 < n)
                        byte = *++src;
                }
                if (a == 0)
                    continue;
                writes++;
                uint32_t pa = sa == 255 ? a : mul8(a, sa);
                if (pa == 0)
                    continue;
                if (pa == 255)
                {
                    out[i] = opaque;
                    continue;
                }
                uint32_t d = out[i];
                uint32_t df = 255 - pa;
                uint32_t ra = blendChannel(pa, d >> 24, pa, df);
                uint32_t rr = blendChannel(sr, (d >> 16) & 255, pa, df);
                uint32_t rg = blendChannel(sg, (d >> 8) & 255, pa, df);
                uint32_t rb = blendChannel(sb, d & 255, pa, df);
                out[i] = (ra << 24) | (rr << 16) | (rg << 8) | rb;
            }
            return writes;
        }
    }
    for (int i = 0; i < n; i++, u++)
    {
        int tu = u;
        if (wrapX && (tu < 0 || tu >= layoutW))
            tu = ((tu % layoutW) + layoutW) % layoutW;
        uint32_t addr = (row + ((uint32_t)tu >> kShift)) & 0x3FFFFF;
        if (addr >= ramSize)
            continue;
        uint32_t byte = ram[addr];
        uint32_t a;
        if (kShift == 3)
            a = ((byte >> (7 - (tu & 7))) & 1) ? 255 : 0;
        else if (kShift == 2)
            a = ((byte >> (6 - 2 * (tu & 3))) & 3) * 85;
        else if (kShift == 1)
            a = ((tu & 1) ? (byte & 15) : (byte >> 4)) * 17;
        else
            a = byte;
        if (a == 0)
            continue;
        writes++;
        uint32_t pa = mul8(a, sa);
        if (pa == 0)
            continue;
        if (pa == 255)
        {
            out[i] = opaque;
            continue;
        }
        uint32_t d = out[i];
        uint32_t df = 255 - pa;
        uint32_t ra = blendChannel(pa, d >> 24, pa, df);
        uint32_t rr = blendChannel(sr, (d >> 16) & 255, pa, df);
        uint32_t rg = blendChannel(sg, (d >> 8) & 255, pa, df);
        uint32_t rb = blendChannel(sb, d & 255, pa, df);
        out[i] = (ra << 24) | (rr << 16) | (rg << 8) | rb;
    }
    return writes;
}

void Ft812Renderer::drawBitmap(int x, int y, int handleIdx, int cell)
{
    drawBitmap(x, y, handles[handleIdx & 31], cell);
}

void Ft812Renderer::drawBitmap(int x, int y, const Handle& h, int cell)
{
    if (h.stride == 0 || h.layoutHeight == 0)
    {
        return;
    }
    uint32_t width = h.width ? h.width : 2048;
    uint32_t height = h.height ? h.height : 2048;

    int x0 = x, y0 = y, x1 = x + (int)width, y1 = y + (int)height;
    if (!clipBox(x0, y0, x1, y1))
    {
        return;
    }

    // Texels per row of the layout.
    uint32_t bits;
    switch (h.format)
    {
        case kL1: bits = 1; break;
        case kL2: bits = 2; break;
        case kL4: bits = 4; break;
        case kRGB565:
        case kARGB1555:
        case kARGB4: bits = 16; break;
        default: bits = 8; break;
    }
    int layoutW = (int)(h.stride * 8 / bits);
    int layoutH = (int)h.layoutHeight;
    uint32_t base = h.source + (uint32_t)cell * h.stride * h.layoutHeight;

    // Fast path: untransformed luminance bitmaps (all the text). With
    // A = E = 256 and B = D = 0 the transform below gives exactly
    // u = px - x + ((128 + C) >> 8), and likewise v; a luminance texel is
    // white (mul8(255, c) == c) with alpha from the bitmap.
    if (ctx.transA == 256 && ctx.transB == 0 && ctx.transD == 0 && ctx.transE == 256 &&
        (h.format == kL1 || h.format == kL2 || h.format == kL4 || h.format == kL8))
    {
        int uOff = ((128 + ctx.transC) >> 8) - x;
        int vOff = ((128 + ctx.transF) >> 8) - y;
        int shift = h.format == kL1 ? 3 : (h.format == kL2 ? 2 : (h.format == kL4 ? 1 : 0));
        bool plain = plainState();
        for (int py = y0; py < y1; py++)
        {
            int v = py + vOff;
            if (v < 0 || v >= layoutH)
            {
                if (!h.wrapY) continue;
                v = ((v % layoutH) + layoutH) % layoutH;
            }
            uint32_t row = base + (uint32_t)v * h.stride;
            if (plain)
            {
                // Without wrapping, only the columns inside the bitmap.
                int pxs = x0, pxe = x1;
                if (!h.wrapX)
                {
                    if (pxs < -uOff) pxs = -uOff;
                    if (pxe > layoutW - uOff) pxe = layoutW - uOff;
                }
                if (pxs >= pxe)
                    continue;
                if (rowPending[py])
                    fillPendingRow(py);
                uint32_t* out = frame + py * this->width + pxs;
                int n = pxe - pxs, u = pxs + uOff;
                switch (shift)
                {
                    case 3: pixelWrites += lumRowPlain<3>(out, n, u, layoutW, h.wrapX, ramG, ramGSize, row, ctx.r, ctx.g, ctx.b, ctx.a); break;
                    case 2: pixelWrites += lumRowPlain<2>(out, n, u, layoutW, h.wrapX, ramG, ramGSize, row, ctx.r, ctx.g, ctx.b, ctx.a); break;
                    case 1: pixelWrites += lumRowPlain<1>(out, n, u, layoutW, h.wrapX, ramG, ramGSize, row, ctx.r, ctx.g, ctx.b, ctx.a); break;
                    default: pixelWrites += lumRowPlain<0>(out, n, u, layoutW, h.wrapX, ramG, ramGSize, row, ctx.r, ctx.g, ctx.b, ctx.a); break;
                }
                continue;
            }
            for (int px = x0; px < x1; px++)
            {
                int u = px + uOff;
                if (u < 0 || u >= layoutW)
                {
                    if (!h.wrapX) continue;
                    u = ((u % layoutW) + layoutW) % layoutW;
                }
                uint32_t addr = (row + ((uint32_t)u >> shift)) & 0x3FFFFF;
                if (addr >= ramGSize) continue;
                uint32_t byte = ramG[addr];
                uint32_t a;
                switch (shift)
                {
                    case 3: a = ((byte >> (7 - (u & 7))) & 1) ? 255 : 0; break;
                    case 2: a = ((byte >> (6 - 2 * (u & 3))) & 3) * 85; break;
                    case 1: a = ((u & 1) ? (byte & 15) : (byte >> 4)) * 17; break;
                    default: a = byte; break;
                }
                if (a == 0)
                    continue;
                plot(px, py, ctx.r, ctx.g, ctx.b, mul8(a, ctx.a));
            }
        }
        return;
    }

    for (int py = y0; py < y1; py++)
    {
        for (int px = x0; px < x1; px++)
        {
            // The transform maps the pixel centre into the bitmap, in 1/256 texels.
            int32_t dx = 2 * (px - x) + 1;
            int32_t dy = 2 * (py - y) + 1;
            int32_t su = (ctx.transA * dx + ctx.transB * dy) / 2 + ctx.transC;
            int32_t sv = (ctx.transD * dx + ctx.transE * dy) / 2 + ctx.transF;
            int u = su >> 8;
            int v = sv >> 8;
            if (u < 0 || u >= layoutW)
            {
                if (!h.wrapX) continue;
                u = ((u % layoutW) + layoutW) % layoutW;
            }
            if (v < 0 || v >= layoutH)
            {
                if (!h.wrapY) continue;
                v = ((v % layoutH) + layoutH) % layoutH;
            }
            uint8_t r, g, b, a;
            if (!texel(h, base, u, v, r, g, b, a) || a == 0)
            {
                continue;
            }
            if (swapRB)
            {
                uint8_t t = r;
                r = b;
                b = t;
            }
            plot(px, py, mul8(r, ctx.r), mul8(g, ctx.g), mul8(b, ctx.b), mul8(a, ctx.a));
        }
    }
}

// ---------------------------------------------------------------- Canvas

void Ft812Renderer::save()
{
    if (stackDepth < 4)
        stack[stackDepth++] = ctx;
}

void Ft812Renderer::restore()
{
    if (stackDepth > 0)
        ctx = stack[--stackDepth];
}

void Ft812Renderer::setColor(uint32_t rgb)
{
    rgb = inRgb(rgb);
    ctx.r = (rgb >> 16) & 255;
    ctx.g = (rgb >> 8) & 255;
    ctx.b = rgb & 255;
}

void Ft812Renderer::setAlpha(uint8_t alpha)
{
    ctx.a = alpha;
}

void Ft812Renderer::setLineWidth(uint16_t sixteenths)
{
    ctx.lineWidth = sixteenths & 4095;
}

void Ft812Renderer::setPointSize(uint16_t sixteenths)
{
    ctx.pointSize = sixteenths & 8191;
}

void Ft812Renderer::setClip(int16_t x, int16_t y, uint16_t w, uint16_t h)
{
    // As SCISSOR_XY and SCISSOR_SIZE store them.
    ctx.scissorX = x & 2047;
    ctx.scissorY = y & 2047;
    ctx.scissorW = w & 4095;
    ctx.scissorH = h & 4095;
}

void Ft812Renderer::setBlend(BlendFactor src, BlendFactor dst)
{
    ctx.blendSrc = (uint8_t)src & 7;
    ctx.blendDst = (uint8_t)dst & 7;
}

void Ft812Renderer::rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    drawRect((float)x0, (float)y0, (float)x1, (float)y1);
}

void Ft812Renderer::point(int16_t x, int16_t y)
{
    drawPoint((float)x, (float)y);
}

void Ft812Renderer::line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    drawLine((float)x0, (float)y0, (float)x1, (float)y1);
}

void Ft812Renderer::bitmap(int16_t x, int16_t y, uint32_t source, BitmapFormat format,
                           uint16_t width, uint16_t height)
{
    uint32_t bits;
    // Line strides as CMD_SETBITMAP works them out.
    switch ((int)format)
    {
        case kARGB1555:
        case kARGB4:
        case kRGB565: bits = 16; break;
        case kL1: bits = 1; break;
        case kL2: bits = 2; break;
        case kL4: bits = 4; break;
        default: bits = 8; break;
    }
    Handle h;
    h.source = source & 0x3FFFFF;
    h.format = (uint8_t)format;
    h.stride = (width * bits + 7) / 8;
    h.layoutHeight = height;
    h.filter = 0;
    h.wrapX = 0;
    h.wrapY = 0;
    h.width = width;
    h.height = height;
    if (width == 0 || height == 0)
        return;
    drawBitmap(x, y, h, 0);
}

void Ft812Renderer::glyph(int16_t x, int16_t y, uint8_t font, uint8_t cell)
{
    drawBitmap(x, y, font & 31, cell & 127);
}

// The coprocessor's CMD_GRADIENT as DisplayList.cpp expands it: the ROM's
// 256-step ramp stretched along the line, in up to three passes, leaving
// bitmap handle 15 set up as the chip does.
void Ft812Renderer::glyph270(int16_t x, int16_t y, uint8_t font, uint8_t cell,
                             uint16_t height)
{
    // The handle and transform BITMAP_SIZE and BITMAP_ROTATE_270 would
    // set, used for this glyph only. (The chip keeps the size on the
    // handle; nothing drawn later shows the difference, as BORDER leaves
    // the area past a glyph's cell transparent.)
    Handle h = handles[font & 31];
    h.filter = 0;
    h.wrapX = 0;
    h.wrapY = 0;
    h.width = (h.width & ~511u) | (height & 511);
    h.height = (h.height & ~511u) | (height & 511);

    const int32_t side = 2 * (height / 2);
    const int32_t a = ctx.transA, b = ctx.transB, c = ctx.transC;
    const int32_t d = ctx.transD, e = ctx.transE, f = ctx.transF;
    ctx.transA = 0;
    ctx.transB = -256;
    ctx.transC = signExtend((uint32_t)(side * 256 - 1) & 0xFFFFFF, 24);
    ctx.transD = 0xFF;
    ctx.transE = 0;
    ctx.transF = 0;
    drawBitmap(x, y, h, cell & 127);
    ctx.transA = a;
    ctx.transB = b;
    ctx.transC = c;
    ctx.transD = d;
    ctx.transE = e;
    ctx.transF = f;
}

void Ft812Renderer::gradient(int16_t x0, int16_t y0, uint32_t rgb0,
                             int16_t x1, int16_t y1, uint32_t rgb1)
{
    rgb0 = inRgb(rgb0);
    rgb1 = inRgb(rgb1);
    Context saved = ctx;
    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t lengthSquared = dx * dx + dy * dy;
    if (lengthSquared == 0)
    {
        ctx.transA = ctx.transB = ctx.transC = -1;
        ctx.transD = ctx.transE = ctx.transF = -1;
    }
    else
    {
        int32_t a = dx * 65536 / lengthSquared;
        int32_t b = dy * 65536 / lengthSquared;
        int64_t dot = (int64_t)x0 * dx + (int64_t)y0 * dy;
        int32_t c = (int32_t)(((int64_t)0x8000 * lengthSquared - dot * 65536) / lengthSquared);
        ctx.transA = signExtend((uint32_t)a & 0x1FFFF, 17);
        ctx.transB = signExtend((uint32_t)b & 0x1FFFF, 17);
        ctx.transC = signExtend((uint32_t)c & 0xFFFFFF, 24);
        ctx.transD = 0;
        ctx.transE = 0;
        ctx.transF = 0;
    }

    uint32_t low = 0, up = 0, down = 0;
    for (int shift = 16; shift >= 0; shift -= 8)
    {
        uint32_t v0 = (rgb0 >> shift) & 255;
        uint32_t v1 = (rgb1 >> shift) & 255;
        low |= (v0 < v1 ? v0 : v1) << shift;
        up |= (v1 > v0 ? v1 - v0 : 0) << shift;
        down |= (v0 > v1 ? v0 - v1 : 0) << shift;
    }

    Handle& h = handles[15];
    h.source = 0x200065;
    h.format = kL8;
    h.stride = 512;
    h.layoutHeight = 1;
    h.filter = 0;
    h.wrapX = 0;
    h.wrapY = 1;
    h.width = 0;
    h.height = 0;
    ctx.handle = 15;

    // Without an alpha or stencil test (the usual case) the three passes
    // below come to one per pixel: the first writes the ramp's texel t as
    // alpha and low as colour (ONE, ZERO), the second blends up by t
    // (DST_ALPHA, ONE; alpha kept), the third down by 255 - t
    // (ONE_MINUS_DST_ALPHA, ONE). Same sums, same pixels, same counts.
    if (lengthSquared != 0 && ctx.alphaFunc == 7 && ctx.stencilFunc == 7 &&
        (ctx.stencilPass == 1 || ctx.stencilWriteMask == 0))
    {
        int bx0 = 0, by0 = 0, bx1 = 2048, by1 = 2048;
        if (clipBox(bx0, by0, bx1, by1))
        {
            uint32_t passes = 1 + (up != 0) + (down != 0);
            uint32_t lowR = (low >> 16) & 255, lowG = (low >> 8) & 255, lowB = low & 255;
            uint32_t upR = (up >> 16) & 255, upG = (up >> 8) & 255, upB = up & 255;
            uint32_t downR = (down >> 16) & 255, downG = (down >> 8) & 255, downB = down & 255;
            for (int py = by0; py < by1; py++)
            {
                if (rowPending[py])
                    fillPendingRow(py);
                uint32_t* out = frame + py * width;
                int32_t dy = 2 * py + 1;
                for (int px = bx0; px < bx1; px++)
                {
                    // As drawBitmap's transformed path maps the pixel centre.
                    int32_t dx = 2 * px + 1;
                    int32_t su = (ctx.transA * dx + ctx.transB * dy) / 2 + ctx.transC;
                    int u = su >> 8;
                    if (u < 0 || u >= 512)
                        continue;
                    uint32_t addr = (h.source + (uint32_t)u) & 0x3FFFFF;
                    if (addr >= ramGSize)
                        continue;
                    uint32_t t = ramG[addr];
                    if (t == 0)
                        continue;
                    pixelWrites += passes;
                    uint32_t r = lowR, g = lowG, b = lowB;
                    if (up != 0)
                    {
                        r = blendChannel(upR, r, t, 255);
                        g = blendChannel(upG, g, t, 255);
                        b = blendChannel(upB, b, t, 255);
                    }
                    if (down != 0)
                    {
                        r = blendChannel(downR, r, 255 - t, 255);
                        g = blendChannel(downG, g, 255 - t, 255);
                        b = blendChannel(downB, b, 255 - t, 255);
                    }
                    out[px] = (t << 24) | (r << 16) | (g << 8) | b;
                }
            }
        }
        ctx = saved;
        return;
    }

    setColor(low);
    ctx.a = 255;
    ctx.blendSrc = 1; // ONE
    ctx.blendDst = 0; // ZERO
    ctx.colorMask = 15;
    drawBitmap(0, 0, 15, 0);
    ctx.colorMask = 14;
    if (up != 0)
    {
        setColor(up);
        ctx.blendSrc = 3; // DST_ALPHA
        ctx.blendDst = 1; // ONE
        drawBitmap(0, 0, 15, 0);
    }
    if (down != 0)
    {
        setColor(down);
        ctx.blendSrc = 5; // ONE_MINUS_DST_ALPHA
        ctx.blendDst = 1; // ONE
        drawBitmap(0, 0, 15, 0);
    }
    ctx = saved;
}

// ---------------------------------------------------------------- Screen

void Ft812Renderer::resetState(uint32_t clearRgb)
{
    resetContext();
    stackDepth = 0;
    clearRgb = inRgb(clearRgb);
    ctx.clearR = (clearRgb >> 16) & 255;
    ctx.clearG = (clearRgb >> 8) & 255;
    ctx.clearB = clearRgb & 255;
    ctx.vertexFormat = 0;
    primitive = -1;
    haveLast = false;
}

void Ft812Renderer::setLimit(const ScreenRect& box)
{
    limitX0 = box.x0 < 0 ? 0 : box.x0;
    limitY0 = box.y0 < 0 ? 0 : box.y0;
    clipCols = box.x1 > kWidth ? kWidth : box.x1;
    clipRows = box.y1 > kHeight ? kHeight : box.y1;
}

void Ft812Renderer::clear()
{
    clear(true, true);
}

void Ft812Renderer::setFont(uint8_t handle, uint32_t source, BitmapFormat format,
                            uint16_t linestride, uint16_t width, uint16_t height)
{
    // The fields as the list words would leave them.
    Handle& h = handles[handle & 31];
    h.source = source & 0x3FFFFF;
    h.format = (uint8_t)format & 31;
    h.stride = linestride & 1023;
    h.layoutHeight = height & 511;
    h.filter = 0;
    h.wrapX = 0;
    h.wrapY = 0;
    h.width = width & 511;
    h.height = height & 511;
}

void Ft812Renderer::drawList(const uint32_t* words, uint32_t count)
{
    drawing = true;
    execute(words, count, false);
}

void Ft812Renderer::beginMeasure()
{
    measuring = true;
    measureX0 = measureY0 = measureX1 = measureY1 = 0;
}

bool Ft812Renderer::endMeasure(ScreenRect& box)
{
    measuring = false;
    box.x0 = (int16_t)measureX0;
    box.y0 = (int16_t)measureY0;
    box.x1 = (int16_t)measureX1;
    box.y1 = (int16_t)measureY1;
    return measureX0 < measureX1;
}
