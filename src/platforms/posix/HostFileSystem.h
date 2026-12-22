#ifndef HOST_FILESYSTEM_H_
#define HOST_FILESYSTEM_H_

#include "Callback.h"
#include "Platform.h"

#include <dirent.h>
#include <string>
#include <vector>

// FileSystem over POSIX stdio and dirent. Tracker paths ("/Projects/x") are
// resolved under a root folder that stands in for the SD card. Files and
// folders whose names start with '.' count as hidden, as FAT's hidden
// attribute does on the device.
//
// Folders at the card's root can be mounted from elsewhere: "Home" is the
// user's home directory ($HOME), so the browser can reach files outside the
// data folder, and "Projects" and "Samples" can be any folder the user
// chooses, with "Export" and "Mod" inside Projects (setMount). A mount hides a real folder of the same name in the
// data folder. Mounts are listed only to the file browsers, never to the
// walks that copy or delete whole trees, and a mount itself cannot be
// renamed or removed. The projects' recents list ("Projects/recents")
// stays in the data folder when Projects is mounted.
class HostFileSystem : public FileSystem
{
  public:
    HostFileSystem();

    // Sets the folder that plays the SD card. Creates it if it is missing.
    bool init(const char* rootDir);
    const char* getRoot() const { return root.c_str(); }

    // Mounts hostDir (absolute) at the root folder name; an empty hostDir
    // removes the mount, so the data folder's own folder shows again.
    void setMount(const char* name, const std::string& hostDir);
    // The folder mounted at name, or "" if none.
    std::string mountedAt(const char* name) const;
    // Where a card path is on this machine.
    std::string hostPathOf(const char* path) const { return hostPath(path); }

    virtual bool isSdCardInserted();
    virtual void setMountEventCallback(CardStateChangeCallback funct);
    virtual bool remount();

    virtual bool exists(const char* path);
    virtual bool rename(const char* oldPath, const char* newPath);
    virtual bool mkdir(uint8_t hidden, const char* path, bool pFlag = true);
    virtual bool remove(const char* path);
    virtual bool removeDirWithFiles(const char* path);
    virtual bool removeOnlyDirFiles(const char* path);

    virtual size_t getFileSize(const char* path);
    virtual size_t getFileSize(FileHandle fileHandle);
    virtual size_t getFileAvailable(FileHandle fileHandle);

    virtual OpenResult openFile(const char* filepath,
                                                  FileOpenMode openMode = kRead,
                                                  FileHandle* fileHandle = 0);
    virtual int32_t readFile(void* destBuf, size_t bufLen, FileHandle file);
    virtual int32_t writeFile(const void* data, size_t dataSize, FileHandle fileHandle);
    virtual bool seekFileCur(int offset, FileHandle fileHandle);
    virtual bool seekFile(uint32_t pos, FileHandle fileHandle);
    virtual void closeFile(FileHandle file, bool deleteOnClose = true);
    virtual void endFile(FileHandle file);
    virtual bool isFileOpen(FileHandle file);
    virtual bool enableFastSeek(FileHandle fileHandle,
                                uint32_t* clmtBuffer,
                                uint32_t clmtElementCount,
                                uint32_t* outDatabaseSector = 0,
                                uint32_t* outSectorsPerCluster = 0);
    virtual bool readSectorsAsync(uint8_t* buffer, uint32_t startSector, uint32_t sectorCount);
    virtual bool pollAsyncRead(bool* outSuccess = 0);
    virtual bool waitAsyncRead();
    virtual bool isAsyncReadBusy();

    virtual int createInstrumentsList(const char* path,
                                      char** list,
                                      uint8_t list_length,
                                      uint32_t* sizeOut);
    virtual int countContainedFiles(const char* path);
    virtual int createFilesList(const char* path,
                                uint8_t start_line,
                                char** list,
                                uint8_t list_length,
                                uint16_t max_used_memory,
                                enListFileFilter filter = enListFileFilter_all);
    virtual void listDirContents(const char* dirpath,
                                 DirContentType contentType,
                                 Callback<bool(const char* name)> nameFilter,
                                 char* namesBuffer,
                                 int namesBufferSize,
                                 int maxNameLen,
                                 int& outNamesCount,
                                 char** fileList);

    virtual int readNbFiles(const char* romPath);

    virtual bool nesDir_open(const char* path);
    virtual bool nesDir_readItem(char* path, uint8_t* isDir, uint8_t* isHid, uint32_t* size);
    virtual void nesDir_close();

  private:
    struct Mount
    {
        std::string name;
        std::string dir;
    };

    std::string hostPath(const char* path) const;
    // The mount that "NAME" or "NAME/..." is in, with the part after NAME
    // in rest, or 0.
    const Mount* inMount(const char* path, const char** rest) const;
    bool isMountPoint(const char* path) const;
    bool isMountName(const char* name) const;
    bool isDirectory(const std::string& hostPath) const;
    bool removeTree(const std::string& hostPath, bool removeTop);

    std::string root;
    std::vector<Mount> mounts; // Home first, if there is $HOME
    CardStateChangeCallback cardStateChangeCallback;
    DIR* nesDir;
    std::string nesDirPath;
};

#endif
