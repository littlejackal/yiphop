#include <stddef.h>
#include <inttypes.h>
#include "mtStructs.h"
#include <assert.h>

void strMtValues::setDefaultTrackName(int trackIdx)
{
    assert(trackIdx < kMaxAllTracksInTrackers);

    if (trackIdx < kSampleTracks)
    {
        sprintf(TrackNames[trackIdx], "Track %d", trackIdx + 1);
    }
    else
    {
        sprintf(midiTrackNames[trackIdx - kSampleTracks], "Midi %d", trackIdx + 1);
    }
}

//=====================================================================
extern int16_t externalRamSampleMemory[];

void SampleAddress32::set(int16_t* p)
{
    if (sizeof(int16_t*) == 4)
    {
        value = (uint32_t)(uintptr_t)p;
        return;
    }
    if (p == NULL)
    {
        value = 0;
        return;
    }
    uintptr_t base = (uintptr_t)externalRamSampleMemory;
    uintptr_t addr = (uintptr_t)p;
    assert(addr >= base && addr - base <= SAMPLE_MEMORY_SIZE); // one past the end is allowed
    value = (uint32_t)(addr - base) + 1;
}

int16_t* SampleAddress32::get() const
{
    if (sizeof(int16_t*) == 4)
        return (int16_t*)(uintptr_t)value;
    if (value == 0 || value - 1 > SAMPLE_MEMORY_SIZE)
        return NULL;
    return (int16_t*)((uint8_t*)externalRamSampleMemory + (value - 1));
}
