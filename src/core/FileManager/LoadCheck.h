#ifndef FILEMANAGER_LOADCHECK_H_
#define FILEMANAGER_LOADCHECK_H_

// yiphop: the project check at load time. Each value that a load has to
// repair (out of range, not a number) is reset and recorded here, and
// written to stderr. When a load ends with repairs, nothing of the project
// is written to disk (workspace autosave, save on quit, Save) until the
// user answers: keep the repaired project, or leave the files as they are
// until another project is opened.

#include <inttypes.h>

class LoadCheck
{
  public:
    static const int kMaxLines = 6;
    static const int kLineSize = 64;

    LoadCheck();

    // A project load starts: forget the last one's repairs and release a
    // hold it left.
    void begin();
    // One repaired value, printf-style ("reverb size 7.7e+35 -> 0.5").
    void fixed(const char* format, ...);
    // The load has finished: with repairs, hold writes and wait for the
    // user's answer.
    void finish();

    // Range checks that repair and record; true when the value was bad.
    bool checkFloat(float& value, float min, float max, float fallback, const char* name);
    bool checkUint(uint32_t value, uint32_t min, uint32_t max, const char* name);

    uint16_t count() const { return fixes; }
    const char* line(int i) const { return lines[i]; }
    int lineCount() const { return fixes < kMaxLines ? fixes : kMaxLines; }

    // The question is up (or about to be) and nothing may be written.
    bool awaitingAnswer() const { return awaiting; }
    // Project writes are held: before the answer, or after "don't save".
    bool writesHeld() const { return held; }
    // keep: the repaired values may be saved; otherwise writes stay held.
    void answer(bool keep);
    // The question has been put on screen (once per load).
    bool questionShown() const { return shown; }
    void setQuestionShown() { shown = true; }

  private:
    void hold(bool on);

    uint16_t fixes;
    bool awaiting;
    bool held;
    bool shown;
    char lines[kMaxLines][kLineSize];
};

extern LoadCheck loadCheck;

#endif /* FILEMANAGER_LOADCHECK_H_ */
