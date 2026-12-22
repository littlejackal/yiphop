#ifndef EFFECTOR_MTEFFECTMODULAR_H_
#define EFFECTOR_MTEFFECTMODULAR_H_

#include <inttypes.h>
#include "mtEffect.h"
#include "tracker_plugin.h"

class mtEffectModular : public mtEffect
{
  public:
    mtEffectModular();
    virtual ~mtEffectModular() {}

    void configurePlugin(const PtfxHeader& hdr,
                         void* scratchMem,
                         uint32_t maxScratchSize,
                         const PtfxHostApi* hostApi,
                         PtfxInitFunc initFunc,
                         PtfxSetParamFunc setParamFunc,
                         PtfxProcessBlockFunc processBlockFunc);
    void unloadPlugin();

    virtual void setParameter(float& value, int idx);
    virtual bool startProcess();
    virtual int32_t processBlock();
    virtual bool getProcessState();
    virtual uint32_t getExpectedProcessLength();

    void onApplyCommitted(int instrumentIdx);

    uint16_t getFlags() const { return m_flags; }
    void setTargetLength(uint32_t len) { m_targetLength = len; }
    void setExtraSamples(uint32_t prependSamples, uint32_t appendSamples)
    {
        m_prependSamples = prependSamples;
        m_appendSamples  = appendSamples;
    }
    void setLoadedData(bool loaded) { processing.isLoadedData = loaded; }

  private:
    uint16_t m_flags;
    uint32_t m_targetLength;
    uint32_t m_prependSamples;
    uint32_t m_appendSamples;
    uint32_t m_inputLength;
    uint32_t m_length;
    uint32_t m_processedSamples;
    bool     m_state;
    float    m_paramValues[12];
    const int16_t* m_srcAddr[kChannels];
    int16_t*       m_dstAddr[kChannels];
    void*          m_scratchMem;
    uint32_t       m_scratchSize;
    const PtfxHostApi* m_hostApi;

    PtfxInitFunc         m_initFunc;
    PtfxSetParamFunc     m_setParamFunc;
    PtfxProcessBlockFunc m_processBlockFunc;
};

extern mtEffectModular sampleEditorModular;

#endif /* EFFECTOR_MTEFFECTMODULAR_H_ */
