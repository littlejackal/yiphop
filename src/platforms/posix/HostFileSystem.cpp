#include "yiphopLog.h"
#include "Callback.h"
#include "HostFileSystem.h"
#include "SdPaths.h"
#include "util_string.h"

#include <algorithm>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace
{

struct HostFile
{
    FILE* fp;
    // Written to since the last flush: stdio may still hold the data, and
    // fstat would report the old size (the .it export's offsets read 0).
    bool dirty;
};

HostFile* asFile(FileSystem::FileHandle handle)
{
    return static_cast<HostFile*>(handle);
}

bool isHiddenName(const char* name)
{
    // Logs/ (the log and crash reports) is the host's, not the
    // Tracker's: the browsers do not show it.
    return name[0] == '.' || strcmp(name, "Logs") == 0;
}

bool isMacMetaFile(const char* name)
{
    return name[0] == '.' && name[1] == '_';
}

bool isMacMetaFolder(const char* name)
{
    return strcmp(name, "__MACOSX") == 0;
}

bool hasExtension(const char* name, const char* ext)
{
    size_t nameLen = strlen(name);
    size_t extLen = strlen(ext);
    if (nameLen < extLen + 2)
        return false;
    const char* p = name + nameLen - extLen;
    if (p[-1] != '.')
        return false;
    for (size_t i = 0; i < extLen; i++)
    {
        if (tolower((unsigned char)p[i]) != tolower((unsigned char)ext[i]))
            return false;
    }
    return true;
}

bool lessByCompareStrings(const char* a, const char* b)
{
    return compareStrings(a, b);
}

// One directory entry with the attributes the FatFs-based code looked at.
struct Entry
{
    const char* name;
    bool isDir;
    uint32_t size;
};

// Reads the next entry, skipping "." and "..". Returns false at the end.
bool readEntry(DIR* dir, const std::string& dirPath, Entry& out)
{
    for (;;)
    {
        struct dirent* de = readdir(dir);
        if (de == 0)
            return false;
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;

        std::string full = dirPath + "/" + de->d_name;
        struct stat st;
        if (stat(full.c_str(), &st) != 0)
            continue;

        out.name = de->d_name;
        out.isDir = S_ISDIR(st.st_mode);
        out.size = S_ISREG(st.st_mode) ? (uint32_t)st.st_size : 0;
        return true;
    }
}

} // namespace

HostFileSystem::HostFileSystem()
    : cardStateChangeCallback(0),
      nesDir(0)
{
}

bool HostFileSystem::init(const char* rootDir)
{
    root = rootDir;
    while (root.size() > 1 && root[root.size() - 1] == '/')
        root.erase(root.size() - 1);

    mounts.clear();
    const char* h = getenv("HOME");
    std::string home = (h != 0 && h[0] == '/') ? h : "";
    while (home.size() > 1 && home[home.size() - 1] == '/')
        home.erase(home.size() - 1);
    if (!home.empty() && isDirectory(home))
        setMount("Home", home);

    if (!isDirectory(root))
    {
        if (::mkdir(root.c_str(), 0755) != 0)
        {
            yiphopLog("yiphop: cannot create data folder %s: %s\n", root.c_str(), strerror(errno));
            return false;
        }
    }
    return true;
}

namespace
{
const char kRecentsPath[] = "Projects/recents";
const char kRecentsFile[] = "/.projects-recents";

const char* skipSlashes(const char* path)
{
    while (path != 0 && *path == '/')
        path++;
    return path;
}

bool isRootPath(const char* path)
{
    return path == 0 || *skipSlashes(path) == 0;
}
} // namespace

void HostFileSystem::setMount(const char* name, const std::string& hostDir)
{
    for (size_t i = 0; i < mounts.size(); i++)
    {
        if (mounts[i].name == name)
        {
            mounts.erase(mounts.begin() + i);
            break;
        }
    }
    if (hostDir.empty())
        return;
    Mount m;
    m.name = name;
    m.dir = hostDir;
    while (m.dir.size() > 1 && m.dir[m.dir.size() - 1] == '/')
        m.dir.erase(m.dir.size() - 1);
    mounts.push_back(m);
}

std::string HostFileSystem::mountedAt(const char* name) const
{
    for (size_t i = 0; i < mounts.size(); i++)
        if (mounts[i].name == name)
            return mounts[i].dir;
    return "";
}

const HostFileSystem::Mount* HostFileSystem::inMount(const char* path, const char** rest) const
{
    if (path == 0)
        return 0;
    path = skipSlashes(path);
    for (size_t i = 0; i < mounts.size(); i++)
    {
        size_t n = mounts[i].name.size();
        if (strncmp(path, mounts[i].name.c_str(), n) == 0 && (path[n] == 0 || path[n] == '/'))
        {
            *rest = path + n;
            return &mounts[i];
        }
    }
    return 0;
}

bool HostFileSystem::isMountPoint(const char* path) const
{
    const char* rest;
    return inMount(path, &rest) != 0 && *skipSlashes(rest) == 0;
}

bool HostFileSystem::isMountName(const char* name) const
{
    for (size_t i = 0; i < mounts.size(); i++)
        if (mounts[i].name == name)
            return true;
    return false;
}

std::string HostFileSystem::hostPath(const char* path) const
{
    const char* rest;
    const Mount* m = inMount(path, &rest);
    if (m != 0)
    {
        if (m->name == "Projects" && strcmp(skipSlashes(path), kRecentsPath) == 0)
            return root + kRecentsFile;
        return m->dir + rest;
    }

    std::string result = root;
    if (path == 0 || path[0] != '/')
        result += '/';
    if (path != 0)
        result += path;
    return result;
}

bool HostFileSystem::isDirectory(const std::string& p) const
{
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool HostFileSystem::isSdCardInserted()
{
    return !root.empty();
}

void HostFileSystem::setMountEventCallback(CardStateChangeCallback funct)
{
    cardStateChangeCallback = funct;
}

bool HostFileSystem::remount()
{
    SdPaths::resetCache();
    return isSdCardInserted();
}

bool HostFileSystem::exists(const char* path)
{
    struct stat st;
    return stat(hostPath(path).c_str(), &st) == 0;
}

bool HostFileSystem::rename(const char* oldPath, const char* newPath)
{
    if (isMountPoint(oldPath) || isMountPoint(newPath))
        return false;
    return ::rename(hostPath(oldPath).c_str(), hostPath(newPath).c_str()) == 0;
}

bool HostFileSystem::mkdir(uint8_t hidden, const char* path, bool pFlag)
{
    (void)hidden;
    (void)pFlag;
    std::string p = hostPath(path);
    if (::mkdir(p.c_str(), 0755) == 0)
        return true;
    // FatFs reported an existing folder as success too.
    return errno == EEXIST;
}

bool HostFileSystem::remove(const char* path)
{
    if (isMountPoint(path))
        return false;
    return ::remove(hostPath(path).c_str()) == 0;
}

bool HostFileSystem::removeTree(const std::string& p, bool removeTop)
{
    DIR* dir = opendir(p.c_str());
    if (dir == 0)
        return false;

    bool ok = true;
    Entry e;
    while (readEntry(dir, p, e))
    {
        std::string child = p + "/" + e.name;
        if (e.isDir)
            ok = removeTree(child, true) && ok;
        else
            ok = (unlink(child.c_str()) == 0) && ok;
    }
    closedir(dir);

    if (ok && removeTop)
        ok = rmdir(p.c_str()) == 0;
    return ok;
}

bool HostFileSystem::removeDirWithFiles(const char* path)
{
    if (isMountPoint(path))
        return false;
    return removeTree(hostPath(path), true);
}

bool HostFileSystem::removeOnlyDirFiles(const char* path)
{
    if (isMountPoint(path))
        return false;
    return removeTree(hostPath(path), false);
}

size_t HostFileSystem::getFileSize(const char* path)
{
    struct stat st;
    if (stat(hostPath(path).c_str(), &st) != 0 || !S_ISREG(st.st_mode))
        return 0;
    return (size_t)st.st_size;
}

size_t HostFileSystem::getFileSize(FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0 || f->fp == 0)
        return 0;
    if (f->dirty)
    {
        fflush(f->fp);
        f->dirty = false;
    }
    struct stat st;
    if (fstat(fileno(f->fp), &st) != 0)
        return 0;
    return (size_t)st.st_size;
}

size_t HostFileSystem::getFileAvailable(FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0 || f->fp == 0)
        return 0;
    long pos = ftell(f->fp);
    size_t size = getFileSize(fileHandle);
    return (pos < 0 || (size_t)pos > size) ? 0 : size - (size_t)pos;
}

FileSystem::OpenResult HostFileSystem::openFile(const char* filepath,
                                                                  FileOpenMode openMode,
                                                                  FileHandle* fileHandle)
{
    HostFile* file;
    bool ownsHandle = (fileHandle == 0);

    if (fileHandle == 0 || *fileHandle == 0)
    {
        file = new HostFile;
        file->fp = 0;
        if (fileHandle != 0)
            *fileHandle = file;
    }
    else
    {
        file = asFile(*fileHandle);
        if (file->fp != 0)
        {
            fclose(file->fp);
            file->fp = 0;
        }
    }

    std::string p = hostPath(filepath);
    FILE* fp = 0;
    switch (openMode)
    {
        case kWriteOpen:
            fp = fopen(p.c_str(), "r+b");
            if (fp == 0)
                fp = fopen(p.c_str(), "w+b");
            break;
        case kWriteAppend:
            fp = fopen(p.c_str(), "r+b");
            if (fp == 0)
                fp = fopen(p.c_str(), "w+b");
            if (fp != 0)
                fseek(fp, 0, SEEK_END);
            break;
        case kWriteCreateNew:
            fp = fopen(p.c_str(), "w+b");
            break;
        default:
            if (!isDirectory(p))
                fp = fopen(p.c_str(), "rb");
            break;
    }
    file->fp = fp;
    file->dirty = false;

    if (fp == 0 && ownsHandle)
    {
        delete file;
        file = 0;
    }

    return OpenResult(fp != 0, static_cast<FileHandle>(file));
}

int32_t HostFileSystem::readFile(void* destBuf, size_t bufLen, FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0 || f->fp == 0)
        return -1;
    size_t n = fread(destBuf, 1, bufLen, f->fp);
    if (n < bufLen && ferror(f->fp))
    {
        clearerr(f->fp);
        return -1;
    }
    return (int32_t)n;
}

int32_t HostFileSystem::writeFile(const void* data, size_t dataSize, FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0 || f->fp == 0)
        return -1;
    size_t n = fwrite(data, 1, dataSize, f->fp);
    f->dirty = true;
    if (n < dataSize && ferror(f->fp))
    {
        clearerr(f->fp);
        return -1;
    }
    return (int32_t)n;
}

bool HostFileSystem::seekFileCur(int offset, FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0 || f->fp == 0)
        return false;
    return offset == 0 || fseek(f->fp, offset, SEEK_CUR) == 0;
}

bool HostFileSystem::seekFile(uint32_t pos, FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0 || f->fp == 0)
        return false;
    return fseek(f->fp, (long)pos, SEEK_SET) == 0;
}

void HostFileSystem::closeFile(FileHandle fileHandle, bool deleteOnClose)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0)
        return;
    if (f->fp != 0)
    {
        fclose(f->fp);
        f->fp = 0;
    }
    if (deleteOnClose)
        delete f;
}

void HostFileSystem::endFile(FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    if (f == 0 || f->fp == 0)
        return;
    fflush(f->fp);
    long pos = ftell(f->fp);
    if (pos >= 0)
    {
        if (ftruncate(fileno(f->fp), (off_t)pos) != 0)
            yiphopLog("yiphop: truncate failed: %s\n", strerror(errno));
    }
}

bool HostFileSystem::isFileOpen(FileHandle fileHandle)
{
    HostFile* f = asFile(fileHandle);
    return f != 0 && f->fp != 0;
}

// Fast seek and raw sector reads use the SD card's FAT layout directly. There
// is no equivalent here; callers fall back to ordinary file reads.
bool HostFileSystem::enableFastSeek(FileHandle, uint32_t*, uint32_t, uint32_t*, uint32_t*)
{
    return false;
}

bool HostFileSystem::readSectorsAsync(uint8_t*, uint32_t, uint32_t)
{
    return false;
}

bool HostFileSystem::pollAsyncRead(bool* outSuccess)
{
    if (outSuccess)
        *outSuccess = false;
    return true;
}

bool HostFileSystem::waitAsyncRead()
{
    return false;
}

bool HostFileSystem::isAsyncReadBusy()
{
    return false;
}

// Lists instrument files named "NN Name.pti" (NN = 1..48) into list[NN - 1].
int HostFileSystem::createInstrumentsList(const char* path,
                                          char** list,
                                          uint8_t list_length,
                                          uint32_t* sizeOut)
{
    std::string dirPath = hostPath(path);
    DIR* dir = opendir(dirPath.c_str());
    if (dir == 0)
        return kListError;

    int found = 0;
    Entry e;
    while (found < list_length && readEntry(dir, dirPath, e))
    {
        if (isHiddenName(e.name) || e.isDir || !hasExtension(e.name, "pti"))
            continue;

        const char* p = e.name;
        if (*p < '0' || *p > '9')
            continue;
        int idx = *p - '0';
        p++;
        if (*p >= '0' && *p <= '9')
        {
            idx = idx * 10 + (*p - '0');
            p++;
        }
        if (*p != ' ')
            continue;
        p++;

        if (idx < 1 || idx > 48 || idx > list_length)
            continue;
        idx--;
        if (list[idx] != 0)
            continue;

        int len = (int)strlen(e.name) - (int)(p - e.name) - 4;
        if (len < 0)
            continue;
        list[idx] = new char[len + 1];
        strncpy(list[idx], p, len);
        list[idx][len] = 0;

        *sizeOut += e.size;
        found++;
    }
    closedir(dir);
    return found;
}

// Counts folders and .wav files, ignoring hidden entries.
int HostFileSystem::countContainedFiles(const char* path)
{
    std::string dirPath = hostPath(path);
    DIR* dir = opendir(dirPath.c_str());
    if (dir == 0)
        return 0;

    int count = 0;
    Entry e;
    while (readEntry(dir, dirPath, e))
    {
        if (isHiddenName(e.name))
            continue;
        if (!e.isDir)
        {
            if (!hasExtension(e.name, "wav"))
                continue;
            if (strlen(path) + strlen(e.name) > 253)
                continue;
        }
        count++;
    }
    closedir(dir);
    return count;
}

int HostFileSystem::createFilesList(const char* path,
                                    uint8_t start_line,
                                    char** list,
                                    uint8_t list_length,
                                    uint16_t max_used_memory,
                                    enListFileFilter filter)
{
    for (uint8_t i = 0; i < list_length; i++)
    {
        if (list[i] != 0)
        {
            delete[] list[i];
            list[i] = 0;
        }
    }

    std::string dirPath = hostPath(path);
    DIR* dir = opendir(dirPath.c_str());
    if (dir == 0)
        return kListError;

    uint8_t n = start_line;
    if (max_used_memory < 255)
    {
        closedir(dir);
        return n;
    }

    uint16_t memoryUsed = 0;
    const bool withMounts =
      isRootPath(path) && (filter == enListFileFilter_folder || filter == enListFileFilter_all);
    for (size_t i = 0; withMounts && i < mounts.size() && n < list_length; i++)
    {
        size_t len = mounts[i].name.size() + 2;
        list[n] = new char[len];
        list[n][0] = '/';
        strcpy(list[n] + 1, mounts[i].name.c_str());
        memoryUsed += (uint16_t)len;
        n++;
    }
    Entry e;
    while (n < list_length && memoryUsed <= max_used_memory - 255 && readEntry(dir, dirPath, e))
    {
        if (isHiddenName(e.name))
            continue;
        if (withMounts && e.isDir && isMountName(e.name))
            continue; // a mount hides a real folder in the data folder
        if (e.isDir && filter != enListFileFilter_folder && filter != enListFileFilter_all)
            continue;

        bool keep = false;
        switch (filter)
        {
            case enListFileFilter_all:
                keep = true;
                break;
            case enListFileFilter_folder:
                keep = e.isDir && !isMacMetaFolder(e.name);
                break;
            case enListFileFilter_wave:
                keep = hasExtension(e.name, "wav") && strlen(path) + strlen(e.name) <= 253;
                break;
            case enListFileFilter_wave_inst:
                keep = (hasExtension(e.name, "wav") || hasExtension(e.name, "pti")) &&
                       strlen(path) + strlen(e.name) <= 253;
                break;
            case enListFileFilter_mod:
                keep = hasExtension(e.name, "mod") || hasExtension(e.name, "it");
                break;
        }
        if (!keep)
            continue;

        uint16_t len = (uint16_t)strlen(e.name) + (e.isDir ? 2 : 1);
        list[n] = new char[len];
        memoryUsed += len;
        if (e.isDir)
        {
            list[n][0] = '/';
            strcpy(list[n] + 1, e.name);
        }
        else
        {
            strcpy(list[n], e.name);
        }
        n++;
    }
    closedir(dir);
    return n;
}

void HostFileSystem::listDirContents(const char* dirpath,
                                     DirContentType contentType,
                                     Callback<bool(const char* name)> nameFilter,
                                     char* namesBuffer,
                                     int namesBufferSize,
                                     int maxNameLen,
                                     int& count,
                                     char** fileList)
{
    std::string dirPath = hostPath(dirpath);
    DIR* dir = opendir(dirPath.c_str());
    if (dir == 0)
    {
        count = 0;
        return;
    }

    int listPos = 0;
    const bool withMounts = contentType == kFolders && isRootPath(dirpath);
    for (size_t i = 0; withMounts && i < mounts.size() && listPos < count; i++)
    {
        int len = (int)mounts[i].name.size() + 2;
        if (len > namesBufferSize || len > maxNameLen)
            continue;
        fileList[listPos++] = namesBuffer;
        namesBuffer[0] = '/';
        strcpy(namesBuffer + 1, mounts[i].name.c_str());
        namesBuffer += len;
        namesBufferSize -= len;
    }
    Entry e;
    while (listPos < count && readEntry(dir, dirPath, e))
    {
        if (isHiddenName(e.name))
            continue;
        if (withMounts && e.isDir && isMountName(e.name))
            continue; // a mount hides a real folder in the data folder

        int nameLen;
        if (contentType == kFolders)
        {
            if (!e.isDir || isMacMetaFolder(e.name))
                continue;
            nameLen = (int)strlen(e.name) + 2;
        }
        else
        {
            if (e.isDir || isMacMetaFile(e.name))
                continue;
            nameLen = (int)strlen(e.name) + 1;
        }

        if (nameFilter && !nameFilter(e.name))
            continue;
        if (nameLen > namesBufferSize)
            break;
        if (nameLen > maxNameLen)
            continue;

        fileList[listPos] = namesBuffer;
        if (e.isDir)
        {
            *namesBuffer = '/';
            namesBuffer++;
        }
        polystrncpy(namesBuffer, e.name, maxNameLen + 1);

        namesBuffer += nameLen;
        namesBufferSize -= nameLen;
        listPos++;
    }
    count = listPos;
    closedir(dir);

    std::sort(fileList, fileList + count, lessByCompareStrings);
}

int HostFileSystem::readNbFiles(const char* romPath)
{
    std::string dirPath = hostPath(romPath);
    DIR* dir = opendir(dirPath.c_str());
    if (dir == 0)
        return 0;

    int total = 0;
    Entry e;
    while (readEntry(dir, dirPath, e))
        total++;
    closedir(dir);
    return total;
}

bool HostFileSystem::nesDir_open(const char* path)
{
    nesDir_close();
    nesDirPath = hostPath(path);
    nesDir = opendir(nesDirPath.c_str());
    return nesDir != 0;
}

bool HostFileSystem::nesDir_readItem(char* path, uint8_t* isDir, uint8_t* isHid, uint32_t* size)
{
    if (nesDir == 0)
        return false;

    Entry e;
    if (!readEntry(nesDir, nesDirPath, e))
        return false;

    *isDir = e.isDir ? 1 : 0;
    *isHid = isHiddenName(e.name) ? 1 : 0;
    if (size != 0)
        *size = e.size;
    strcpy(path, e.name);
    return true;
}

void HostFileSystem::nesDir_close()
{
    if (nesDir != 0)
    {
        closedir(nesDir);
        nesDir = 0;
    }
}
