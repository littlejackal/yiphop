#ifndef FILEMANAGER_PROJECTSAVE_H_
#define FILEMANAGER_PROJECTSAVE_H_

#include "FileManagerOperation.h"
#include <stddef.h>

#include <inttypes.h>

class ProjectSave : public FileManagerOperation
{
  public:
    ProjectSave()
      : isIncrementalSave(false),
        existingInstrumentsList(NULL),
        existingInstrumentsSizeOut(0)
    {
    }
  private:
  public:
    virtual void update();
    virtual float getProgress();

    bool saveProject(char* projectPathToSave, char* projectNameToSave);

  private:
    enum ProjectSaveStep
    {
        initStep,
        copyProjectFile,
        copyPatternFiles,
        copyInstrumentFiles,
        finishStep
    };

    ProjectSaveStep operationStep;

    int currentInstrument;
    int currentPattern;
    uint8_t copyStep;

    uint32_t instrumentsSizeTotal;
    uint32_t instrumentsSizeCopied;

    bool isIncrementalSave;
    char** existingInstrumentsList;
    uint32_t existingInstrumentsSizeOut;

    void saveProjectInit();
    void copyProject();
    bool copyPaterns(int& idx);
    bool copyInstruments(int idx, uint8_t& copyState);
    void saveProjectFinish();

    void listProjectExistingInstruments();
    void clearExistingInstrumentList();
    void operationError();

    uint32_t calcWorkspaceInstrumentsSize();
};

#endif /* FILEMANAGER_PROJECTSAVE_H_ */
