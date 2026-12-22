#include "OemData.h"

#include "yiphopLog.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

namespace
{
bool isDir(const std::string& path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

// mkdir -p
bool makeDirs(const std::string& path)
{
    if (path.empty() || isDir(path))
        return true;
    std::string::size_type slash = path.rfind('/');
    if (slash != std::string::npos && slash > 0 && !makeDirs(path.substr(0, slash)))
        return false;
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}

const OemFile* builtIn(const char* path)
{
    for (const OemFile* f = kOemFiles; f->path != 0; f++)
        if (strcmp(f->path, path) == 0)
            return f;
    return 0;
}

// The number in a version.txt, or -1.
int versionOf(const char* text, unsigned size)
{
    char buf[16];
    unsigned n = size < sizeof(buf) - 1 ? size : sizeof(buf) - 1;
    memcpy(buf, text, n);
    buf[n] = 0;
    return buf[0] >= '0' && buf[0] <= '9' ? atoi(buf) : -1;
}

int installedVersion(const std::string& dataDir)
{
    FILE* f = fopen((dataDir + "/System/version.txt").c_str(), "rb");
    if (f == 0)
        return -1;
    char buf[16];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    return versionOf(buf, (unsigned)n);
}

bool writeFile(const std::string& path, const OemFile& file)
{
    FILE* f = fopen(path.c_str(), "wb");
    if (f == 0)
        return false;
    bool ok = fwrite(file.data, 1, file.size, f) == file.size;
    return fclose(f) == 0 && ok;
}
} // namespace

bool hostSetUpDataFolder(const std::string& dataDir)
{
    if (!isDir(dataDir))
    {
        if (!makeDirs(dataDir))
        {
            yiphopLog("yiphop: cannot create the data folder %s: %s", dataDir.c_str(),
                      strerror(errno));
            return false;
        }
        yiphopLog("yiphop: created the data folder %s", dataDir.c_str());
    }

    const OemFile* version = builtIn("System/version.txt");
    int ours = version != 0 ? versionOf((const char*)version->data, version->size) : 0;
    int theirs = installedVersion(dataDir);
    if (theirs >= ours)
        return true;

    for (const char* const* d = kOemDirs; *d != 0; d++)
        makeDirs(dataDir + "/" + *d);
    int written = 0;
    for (const OemFile* f = kOemFiles; f->path != 0; f++)
    {
        if (!writeFile(dataDir + "/" + f->path, *f))
        {
            yiphopLog("yiphop: cannot write %s/%s: %s", dataDir.c_str(), f->path, strerror(errno));
            return false;
        }
        written++;
    }
    if (theirs < 0)
        yiphopLog("yiphop: wrote the System files (%d) to %s/System", written, dataDir.c_str());
    else
        yiphopLog("yiphop: updated the System files (version %d -> %d) in %s/System", theirs, ours,
                  dataDir.c_str());
    return true;
}
