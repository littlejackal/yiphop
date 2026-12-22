#ifndef INTERFACE_INFOVIEWER_H_
#define INTERFACE_INFOVIEWER_H_

#include <stddef.h>
#include "config.h"
#include "core/modulesBase.h"

#include <inttypes.h>

class cInfoViewer : public ModuleBase
{
  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}

    cInfoViewer()
        : titleText(),
          scrollStatusText(),
          frameData(),
          label(),
          bgLabel(-1),
          image(-1),
          infoTextBox(-1),
          currentFileIndex(0),
          filesCount(0),
          siblingFiles(NULL),
          textFileBuf(NULL),
          lineOffsets(NULL),
          totalTextLines(0),
          scrollLine(0),
          ansiBlittedScroll(-1),
          ansiLoadedFont(NULL),
          ansiRingHead(0),
          ansiCols(80),
          ansiActive(false),
          ansiNeedsBlit(false),
          refreshImageState(0),
          currentDir(),
          initialFileName(),
          returnModule(NULL)
    {
        // Not value-initialized in the list above: for an array of a class
        // type MIPSpro calls __vec_new_eh_zero, which its runtime lacks.
        for (int i = 0; i < 2; i++)
            doubleArrow[i] = strLabelData();
    }
    ~cInfoViewer() {}

    static bool isImageFile(const char* name);
    static bool isAnsiFile(const char* name);
    static bool isTextFile(const char* name);
    static bool isViewableFile(const char* name);

    void openFile(const char* dirPath, const char* fileName, ModuleBase* callerModule);

    void setDefaultScreenFunct();
    void showDefaultScreen();

    // C++98 stand-in for a scoped enum: Name::value works, and it
    // takes the same storage as the enum's underlying type.
    struct PageType
    {
        enum type
        {
            kNone = 0,
            kImage,
            kText,
            kAnsi
        };

        PageType() : value_(0) {}
        PageType(type e) : value_(e) {}
        operator type() const { return (type)value_; }

      private:
        uint8_t value_;
    };

    void scanSiblingFiles();
    void refreshCurrentFile();
    void nextFile();
    void previousFile();
    void scrollText(int deltaLines);
    void closeViewer();

    PageType getCurrentFileType() const;
    bool isScrollablePage() const;

    char titleText[64];
    char scrollStatusText[24];

    strLabelData doubleArrow[2];
    strFrameData frameData;

    hControl label[8];
    hControl bgLabel;

    hControl image;
    hControl infoTextBox;

    int currentFileIndex;
    int filesCount;
    char** siblingFiles;

    // Scrollable text / ANSI state (backed by externalRamScratchBuff)
    char* textFileBuf;
    uint32_t* lineOffsets;
    int totalTextLines;
    int scrollLine;

    // ANSI/CP437 SD-font renderer state (0 B permanent SDRAM)
    int ansiBlittedScroll;
    const char* ansiLoadedFont;
    uint8_t ansiRingHead;
    uint8_t ansiCols;
    bool ansiActive;
    bool ansiNeedsBlit;

    uint8_t refreshImageState;

    char currentDir[kMaxFilePathLen + 1];
    char initialFileName[kMaxFileNameLen + 1];
    ModuleBase* returnModule;

  private:
    bool loadAnsiFont(const char* sauceFontName);
    bool tryLoadAnsiFont(FileSystem* fs, const char* name);
    void blitAnsiViewport();
    void updateAnsiScrollLabel();
    void buildLineIndex();
    void refreshTextWindow();
    void updateActionButtons();
};

extern cInfoViewer infoViewer;

#endif /* INTERFACE_INFOVIEWER_H_ */
