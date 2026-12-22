#include "displayBench.h"

#include <stddef.h>

namespace displayBench
{
bool enabled = false;
uint64_t stageUs[kStageCount];
uint32_t stageCalls[kStageCount];
uint32_t listsBuilt = 0;
uint32_t framesComposed = 0;
uint32_t controlsDirect = 0;
uint32_t controlsFromLists = 0;
uint64_t pixelsComposed = 0;

namespace
{
Clock clock = NULL;
int depth[kStageCount];
} // namespace

void setClock(Clock c)
{
    clock = c;
}

Timed::Timed(Stage s) : stage(s), start(0), counted(false)
{
    if (!enabled || clock == NULL)
    {
        return;
    }
    if (depth[stage]++ == 0)
    {
        counted = true;
        start = clock();
    }
}

Timed::~Timed()
{
    if (!enabled || clock == NULL)
    {
        return;
    }
    if (counted)
    {
        stageUs[stage] += clock() - start;
        stageCalls[stage]++;
    }
    depth[stage]--;
}
} // namespace displayBench
