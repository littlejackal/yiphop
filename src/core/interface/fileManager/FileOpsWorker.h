#ifndef INTERFACE_FILEMANAGER_FILEOPSWORKER_H_
#define INTERFACE_FILEMANAGER_FILEOPSWORKER_H_

#include <stddef.h>
#include "Platform.h"
#include "config.h"

#include <inttypes.h>

class FileOpsWorker
{
  public:
    FileOpsWorker()
        : fs(NULL),
          scratch(NULL),
          ioBuffer(NULL),
          opType(OpType::kNone),
          state(State::kIdle),
          srcRootDir(),
          dstRootDir(),
          activeProjPath(),
          totalItems(0),
          currentItemIdx(0),
          completedItems(0),
          skippedItems(0),
          stickyCollisionAction(CollisionAction::kNone),
          pendingSrcPath(),
          pendingDstPath(),
          pendingItemName(),
          pendingIsFolder(false),
          dirDepth(0),
          scanActive(false),
          scanItemIdx(0),
          totalBytes(0),
          bytesCompleted(0),
          totalFiles(0),
          filesCompleted(0),
          fileCopyActive(false),
          srcFileHandle(NULL),
          dstFileHandle(NULL),
          currentFileSize(0),
          currentFileCopied(0),
          currentItemLabel(),
          collisionTargetName(),
          errorMsg()
    {
    }
  private:
  public:
    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct OpType
    {
        enum type
        {
            kNone = 0,
            kCopy,
            kMove,
            kDelete
        };

        OpType() : value_(0) {}
        OpType(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct State
    {
        enum type
        {
            kIdle = 0,
            kRunning,
            kWaitCollision,
            kDone,
            kCancelled,
            kError
        };

        State() : value_(0) {}
        State(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct CollisionAction
    {
        enum type
        {
            kNone = 0,
            kOverwrite,
            kSkip,
            kAutoRename,
            kCancel
        };

        CollisionAction() : value_(0) {}
        CollisionAction(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    struct BatchItem
    {
        char name[kMaxFileNameLen + 1];
        bool isFolder;
    };

    struct DirFrame
    {
        char srcDir[kMaxFilePathLen + 1];
        char dstDir[kMaxFilePathLen + 1];
        uint32_t entryIndex;
    };

    static const int kMaxBatchItems = kMaxFilesListLength;
    static const int kMaxDirDepth = 16;
    static const uint32_t kCopyIoBufBytes = 32 * 1024;

    struct ScratchLayout
    {
        BatchItem items[kMaxBatchItems];
        DirFrame dirStack[kMaxDirDepth];
    };

    void init(FileSystem* fileSystem, uint8_t* scratchMem, uint32_t scratchBytes, uint8_t* ioBuf);

    bool startBatch(OpType op,
                    const char* srcDir,
                    const char* dstDir,
                    const BatchItem* items,
                    int itemCount,
                    const char* activeProjectPath);

    void step();
    void resolveCollision(CollisionAction action, bool applyToAll);
    void cancel();
    void reset();

    State getState() const { return state; }
    OpType getOpType() const { return opType; }
    bool isScanning() const { return scanActive; }
    int getCompletedCount() const { return completedItems; }
    int getTotalCount() const { return totalItems; }
    int getSkippedCount() const { return skippedItems; }
    int getDisplayCurrentIndex() const;
    int getDisplayTotalCount() const;
    int getProgressPercent() const;
    const char* getCurrentItemName() const { return currentItemLabel; }
    const char* getCollisionTargetName() const { return collisionTargetName; }
    const char* getErrorMessage() const { return errorMsg; }

    static bool isProtectedPath(const char* relPath, const char* activeProjectPath);
    static bool isSelfOrDescendant(const char* srcPath, const char* dstDir);
    static void normalizePath(const char* inPath, char* outPath, int outSize);
    static bool joinPath(const char* dir, const char* name, char* outPath, int outSize);
    static bool makeAutoRenamePath(FileSystem* fs,
                                   const char* dstDir,
                                   const char* origName,
                                   bool isFolder,
                                   char* outPath,
                                   int outSize);

  private:
    void stepScan();
    void beginNextTopItem();
    void executeResolvedTopItem(const char* srcPath, const char* dstPath, bool isFolder);
    void stepActiveFileCopy();
    void stepDirCopy();
    bool startFileCopy(const char* srcPath, const char* dstPath);
    void closeOpenFiles();
    void failWith(const char* msg);

    FileSystem* fs;
    ScratchLayout* scratch;
    uint8_t* ioBuffer;

    OpType opType;
    State state;

    char srcRootDir[kMaxFilePathLen + 1];
    char dstRootDir[kMaxFilePathLen + 1];
    char activeProjPath[kMaxFilePathLen + 1];

    int totalItems;
    int currentItemIdx;
    int completedItems;
    int skippedItems;

    CollisionAction stickyCollisionAction;
    char pendingSrcPath[kMaxFilePathLen + 1];
    char pendingDstPath[kMaxFilePathLen + 1];
    char pendingItemName[kMaxFileNameLen + 1];
    bool pendingIsFolder;

    int dirDepth;

    // Pre-scan state for byte-weighted copy progress
    bool scanActive;
    int scanItemIdx;
    uint64_t totalBytes;
    uint64_t bytesCompleted;
    int totalFiles;
    int filesCompleted;

    bool fileCopyActive;
    FileSystem::FileHandle srcFileHandle;
    FileSystem::FileHandle dstFileHandle;
    uint64_t currentFileSize;
    uint64_t currentFileCopied;

    char currentItemLabel[64];
    char collisionTargetName[kMaxFileNameLen + 1];
    char errorMsg[64];
};

#endif /* INTERFACE_FILEMANAGER_FILEOPSWORKER_H_ */
