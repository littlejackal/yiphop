#ifndef TRACKERIMPL_H_
#define TRACKERIMPL_H_

#include "Tracker.h"

// Tracker is the main entry point to the module.
// It is instanced, initialized and driven by the client code.
class TrackerImpl : public Tracker
{
  public:
    virtual void init(Platform* platform);
    virtual void update();
    virtual void updateAudioBuffers(void* left, void* right, int length);
    virtual void updateInputAudioBuffers(void* dataI2s, int length);
    virtual void (*getStartDisplayFunc())(Platform*);

    static TrackerImpl* getInstance();
    virtual Platform* getPlatform();

  protected:
    Platform* platform;
};

#endif /* TRACKERIMPL_H_ */
