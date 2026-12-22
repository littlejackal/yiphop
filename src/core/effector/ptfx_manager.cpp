// yiphop does not load .ptfx plugins (they are ARM machine code). This manager
// keeps the interface the sample editor uses but only ever lists the built-in
// effects: no plugin is loaded and there is no "Load Effect..." entry.

#include <string.h>
#include <inttypes.h>
#include "ptfx_manager.h"
#include "sampleEditor/sampleEditor.h"

#include <cstring>

PtfxEntry PtfxManager::s_activeEntry;
PtfxHeader PtfxManager::s_activeHeader;
char* PtfxManager::s_effectDisplayNames[kBuiltInEffectsCount + 2];
bool PtfxManager::s_initialized = false;
bool PtfxManager::s_hasLoadedPlugin = false;

static const uint16_t kNoListIndex = 0xFFFF;

void PtfxManager::rebuildEffectDisplayNames()
{
    memset(s_effectDisplayNames, 0, sizeof(s_effectDisplayNames));
    for (uint16_t i = 0; i < kBuiltInEffectsCount; i++)
    {
        s_effectDisplayNames[i] = effectNamesLabels[i];
    }
}

void PtfxManager::initEffectList()
{
    if (!s_initialized)
    {
        memset(&s_activeEntry, 0, sizeof(s_activeEntry));
        memset(&s_activeHeader, 0, sizeof(s_activeHeader));
        s_initialized = true;
    }
    rebuildEffectDisplayNames();
}

bool PtfxManager::hasLoadedPlugin()
{
    return false;
}

const PtfxEntry* PtfxManager::getActivePlugin()
{
    return 0;
}

const char* PtfxManager::getActivePluginDisplayName()
{
    return "";
}

const PtfxHeader& PtfxManager::getActiveHeader()
{
    return s_activeHeader;
}

bool PtfxManager::loadPluginFromPath(const char*, mtEffectModular&)
{
    return false;
}

bool PtfxManager::reloadActivePlugin(mtEffectModular&)
{
    return false;
}

char** PtfxManager::getEffectListNames()
{
    return s_effectDisplayNames;
}

uint16_t PtfxManager::getTotalEffectListCount()
{
    return kBuiltInEffectsCount;
}

bool PtfxManager::isLoadedPluginListIndex(uint16_t)
{
    return false;
}

bool PtfxManager::isLoadEffectListIndex(uint16_t)
{
    return false;
}

uint16_t PtfxManager::getLoadEffectListIndex()
{
    return kNoListIndex;
}
