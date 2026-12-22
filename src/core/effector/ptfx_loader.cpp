// yiphop does not load .ptfx plugins. These functions keep the interface the
// sample editor and mtEffectModular use, and report that nothing can be loaded.

#include <inttypes.h>
#include "ptfx_loader.h"

uint8_t* PtfxLoader::getCodeBuffer()
{
    return 0;
}

uint32_t PtfxLoader::getMaxCodeSize()
{
    return 0;
}

void* PtfxLoader::getScratchBuffer()
{
    return 0;
}

uint32_t PtfxLoader::getMaxScratchSize()
{
    return 0;
}

const PtfxHostApi* PtfxLoader::getHostApi()
{
    return 0;
}

bool PtfxLoader::loadSecondaryWavFile(const char*)
{
    return false;
}

const int16_t* PtfxLoader::getSecondarySample(uint32_t* outFrames, uint8_t* outChannels)
{
    if (outFrames)
        *outFrames = 0;
    if (outChannels)
        *outChannels = 0;
    return 0;
}

void PtfxLoader::setSelectedFilePath(uint8_t, const char*) {}

const char* PtfxLoader::getSelectedFilePath(uint8_t)
{
    return "";
}

void PtfxLoader::clearSelectedFiles() {}

void PtfxLoader::syncInstructionCache(void*, uint32_t) {}

bool PtfxLoader::readHeader(const char*, PtfxHeader&)
{
    return false;
}

bool PtfxLoader::loadPlugin(const char*,
                            PtfxHeader&,
                            PtfxInitFunc&,
                            PtfxSetParamFunc&,
                            PtfxProcessBlockFunc&)
{
    return false;
}
