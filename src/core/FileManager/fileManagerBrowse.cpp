#include <stddef.h>
#include <inttypes.h>
#include "fileManagerDefs.h"
#include "mtConfig.h"
#include "mtStructs.h"

#include "util_string.h"

#include "SdPaths.h"
#include "fileManager.h"

#include <algorithm>

uint32_t cFileManager::getSampleFileMemoryUsage(const char* filePath, bool* outIsStereo)
{
    if (outIsStereo != NULL)
    {
        *outIsStereo = false;
    }

    if (filePath == NULL || filePath[0] == '\0')
    {
        return 0;
    }

    uint32_t size = getWaveSizeAfterConversion(filePath, stereoSampleMode, outIsStereo);
    if (size == 0)
    {
        size = getInstrumentSampleSizeIfValid(filePath, outIsStereo);
    }
    return size;
}

///====================================================================================================
///====================================================================================================
///====================================================================================================
const char* cFileManager::getProjectsDefaultPath()
{
    return cDefaultProjectsPath;
}

const char* cFileManager::getModsDefaultPath()
{
    return cModsPath;
}

void cFileManager::createProjectsAndModFolders()
{
    if (!fileSystem->exists(cDefaultProjectsPath))
    {
        fileSystem->mkdir(0, cDefaultProjectsPath);
    }

    if (!fileSystem->exists(cModsPath))
    {
        fileSystem->mkdir(0, cModsPath);
    }
}

void cFileManager::createPatchesFolder()
{
    SdPaths::ensureDir(fileSystem, SdPaths::synthPatchesDir(fileSystem));
}
