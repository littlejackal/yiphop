#ifndef SOURCE_INTERRUPTSCONTROL_H_
#define SOURCE_INTERRUPTSCONTROL_H_

extern void enableAudioInterrupt();
extern void disableAudioInterrupt();

#define ENABLE_AUDIO_INTERRUPTS()  enableAudioInterrupt()
#define DISABLE_AUDIO_INTERRUPTS() disableAudioInterrupt()

// The guards above mask the audio, as the Tracker masks its audio interrupt.
// Like the hardware's, they do not nest: one enable undoes any number of
// disables.
//
// An allowed section is the opposite: between allowAudioBegin() and
// allowAudioEnd() the caller touches nothing the audio engine reads or
// writes, so a platform may run the audio meanwhile. Sections nest. Prefer
// AudioAllowed, which ends the section on every way out of a scope.
extern void allowAudioBegin();
extern void allowAudioEnd();

class AudioAllowed
{
  public:
    AudioAllowed() { allowAudioBegin(); }
    ~AudioAllowed() { allowAudioEnd(); }

  private:
    AudioAllowed(const AudioAllowed&);
    AudioAllowed& operator=(const AudioAllowed&);
};

#endif /* SOURCE_INTERRUPTSCONTROL_H_ */
