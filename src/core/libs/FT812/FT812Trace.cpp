#include "FT812Trace.h"

#include "DisplayList.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace ft812Trace
{
namespace
{
const int kMaxOwners = 64;
const int kMaxEntries = 2048;

struct Entry
{
    int owner;
    const char* function;
    uint32_t count;
};

Entry entries[kMaxEntries];
int entryCount = 0;
uint32_t builds[kMaxOwners + 1]; // [0]: no owner
int owner = kNoOwner;
const char* const* ownerNames = NULL;
int ownerNameCount = 0;
bool overflowed = false;

int slot(int control)
{
    return (control >= 0 && control < kMaxOwners) ? control + 1 : 0;
}

void ownerName(int control, char* buffer, size_t size)
{
    if (control == kNoOwner)
    {
        snprintf(buffer, size, "no control");
    }
    else if (ownerNames != NULL && control < ownerNameCount && ownerNames[control] != NULL)
    {
        snprintf(buffer, size, "%s (%d)", ownerNames[control], control);
    }
    else
    {
        snprintf(buffer, size, "control %d", control);
    }
}

int compareEntries(const void* a, const void* b)
{
    const Entry* x = (const Entry*)a;
    const Entry* y = (const Entry*)b;
    if (x->owner != y->owner)
        return x->owner < y->owner ? -1 : 1;
    if (x->count != y->count)
        return x->count > y->count ? -1 : 1;
    return strcmp(x->function, y->function);
}

void summary()
{
    qsort(entries, entryCount, sizeof(Entry), compareEntries);
    uint32_t total = 0;
    fprintf(stderr, "ft812 calls (YIPHOP_FT812), by control:\n");
    int i = 0;
    while (i < entryCount)
    {
        const int current = entries[i].owner;
        uint32_t ownerTotal = 0;
        int j = i;
        for (; j < entryCount && entries[j].owner == current; j++)
        {
            ownerTotal += entries[j].count;
        }
        char name[48];
        ownerName(current, name, sizeof name);
        if (current == kNoOwner)
        {
            fprintf(stderr, "  %-24s %9lu calls\n", name, (unsigned long)ownerTotal);
        }
        else
        {
            fprintf(stderr, "  %-24s %9lu calls in %lu builds\n", name, (unsigned long)ownerTotal,
                    (unsigned long)builds[slot(current)]);
        }
        for (; i < j; i++)
        {
            fprintf(stderr, "      %-28s %9lu\n", entries[i].function,
                    (unsigned long)entries[i].count);
        }
        total += ownerTotal;
    }
    fprintf(stderr, "  total %lu calls%s\n", (unsigned long)total,
            overflowed ? " (table full: some not counted)" : "");
    // Lists that did not fit draw nothing on the list path: worth knowing.
    fprintf(stderr, "  display lists that overflowed: %lu; commands dropped: %lu\n",
            (unsigned long)displayList::overflows, (unsigned long)displayList::droppedCommands);
}

struct Init
{
    Init()
    {
        const char* value = getenv("YIPHOP_FT812");
        enabled = value != NULL && value[0] != '\0' && strcmp(value, "0") != 0;
        if (enabled)
        {
            atexit(summary);
        }
    }
};
} // namespace

bool enabled = false;
uint32_t total = 0;
namespace
{
Init init;
}

void call(const char* function)
{
    // Function names are string literals: compare by address.
    for (int i = entryCount - 1; i >= 0; i--)
    {
        if (entries[i].function == function && entries[i].owner == owner)
        {
            entries[i].count++;
            return;
        }
    }
    if (entryCount == kMaxEntries)
    {
        overflowed = true;
        return;
    }
    entries[entryCount].owner = owner;
    entries[entryCount].function = function;
    entries[entryCount].count = 1;
    entryCount++;
}

void setOwner(int control)
{
    owner = (control >= 0 && control < kMaxOwners) ? control : kNoOwner;
    if (enabled && owner != kNoOwner)
    {
        builds[slot(owner)]++;
    }
}

void setOwnerNames(const char* const* names, int count)
{
    ownerNames = names;
    ownerNameCount = count;
}
} // namespace ft812Trace
