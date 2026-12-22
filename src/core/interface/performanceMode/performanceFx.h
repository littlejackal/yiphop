
#ifndef INTERFACE_PERFORMANCEMODE_PERFORMANCEFX_H_
#define INTERFACE_PERFORMANCEMODE_PERFORMANCEFX_H_

#include <inttypes.h>

struct fxSetup
{
    int16_t min;
    int16_t max;

    const char* alternativeValuesLabels;
    uint8_t alternativeValuesLabelsLength;

    // id fxow zerowanych przez ten fx
    uint8_t blockedFx1;
    uint8_t blockedFx2;

    bool isGlobalFx;
};

class cPerformFx
{
  public:
    cPerformFx(uint8_t fxId,
               const char* fxName,
               void (*fxSetFunct)(uint8_t trackIdx, int16_t value),
               void (*fxClearFunct)(uint8_t trackIdx),
               const fxSetup* fxSetup);
    ~cPerformFx() {}

    uint8_t id;
    const char* name;
    void (*setFunct)(uint8_t trackIdx, int16_t value);
    void (*clearFunct)(uint8_t trackIdx);
    const fxSetup* setup;
};

#endif /* INTERFACE_PERFORMANCEMODE_PERFORMANCEFX_H_ */
