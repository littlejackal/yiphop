#ifndef CONFIG_CONFIG_H_
#define CONFIG_CONFIG_H_

// yiphop: on the host these are the same guard as disableAudioInterrupt()
// and enableAudioInterrupt() (interruptsControl.h): the audio is the only
// interrupt-like thing that runs alongside the Tracker's code.
extern void disableGlobalInterrupts();
extern void enableGlobalInterrupts();
#define DISABLE_GLOBAL_INTERRUPTS() disableGlobalInterrupts()
#define ENABLE_GLOBAL_INTERRUPTS()  enableGlobalInterrupts()

// Memory placement attributes from the MCU linker scripts; plain memory here.
#define DMAMEM
#define AUDIO_CORE_FLASH
#define AUDIO_CORE_RAM
#define OCRAM_BSS_SECTION

static const int kMaxFilesListLength = 256;
static const int kMaxFilePathLen = 255;
static const int kMaxFileNameLen = 80;

// !!! important: this value is supposed to be 0 if we do not include Synth
// if you need "independent" number of synth instruments use "kSynthInstrumentsCount" from
// mtStruth.h witch is always (3), this allows this constant to be used instead of the whole
// definition
static const int kSynthParts = 0;

static const int kRedFrameWidth = 24;

static const int kMidiChannelsPerPort = 16;
static const int kSynthMaxVoices = 8;
static const int kSynthCCs = 8;
static const int kSends = 2;

const char* const kWorkspaceFolder = "Workspace";

#endif /* CONFIG_CONFIG_H_ */
