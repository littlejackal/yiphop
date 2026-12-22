#include "yiphopLog.h"
#include "LoadCheck.h"

#include "fileManager.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

LoadCheck loadCheck;

LoadCheck::LoadCheck() : fixes(0), awaiting(false), held(false), shown(false)
{
    memset(lines, 0, sizeof(lines));
}

void LoadCheck::begin()
{
    fixes = 0;
    awaiting = false;
    shown = false;
    memset(lines, 0, sizeof(lines));
    hold(false);
}

void LoadCheck::fixed(const char* format, ...)
{
    char text[kLineSize];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);

    yiphopLog("yiphop: project check: %s\n", text);
    if (fixes < kMaxLines)
    {
        strncpy(lines[fixes], text, kLineSize - 1);
        lines[fixes][kLineSize - 1] = 0;
    }
    if (fixes < 0xFFFF)
        fixes++;
}

void LoadCheck::finish()
{
    if (fixes == 0)
        return;
    yiphopLog("yiphop: project check: %u value(s) repaired; nothing is saved until you answer\n",
            (unsigned)fixes);
    awaiting = true;
    hold(true);
}

bool LoadCheck::checkFloat(float& value, float min, float max, float fallback, const char* name)
{
    // NaN fails both comparisons. A nonzero value this small is no setting
    // anyone made: a float read with its bytes reversed looks like this.
    // Tested on the bits: with flush-to-zero (IRIX) a denormal compares
    // equal to 0.0f.
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    uint32_t exponent = (bits >> 23) & 0xFF;
    bool tiny = (bits & 0x7FFFFFFF) != 0 && exponent < 27; // below about 1e-30
    if (value >= min && value <= max && !tiny)
        return false;
    fixed("%s %g -> %g", name, (double)value, (double)fallback);
    value = fallback;
    return true;
}

bool LoadCheck::checkUint(uint32_t value, uint32_t min, uint32_t max, const char* name)
{
    if (value >= min && value <= max)
        return false;
    // The caller resets the field; only the record is made here.
    fixed("%s %lu out of %lu..%lu", name, (unsigned long)value, (unsigned long)min,
          (unsigned long)max);
    return true;
}

void LoadCheck::answer(bool keep)
{
    awaiting = false;
    if (keep)
    {
        yiphopLog("yiphop: project check: repairs kept\n");
        hold(false);
        // The repairs are changes: save them like any other edit.
        newFileManager.setProjectStructChanged();
    }
    else
    {
        yiphopLog("yiphop: project check: not saving this project until another is opened\n");
    }
}

void LoadCheck::hold(bool on)
{
    held = on;
    newFileManager.setWorkspaceSaveSuspended(on);
}
