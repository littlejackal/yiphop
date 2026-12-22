#ifndef LIBS_NEWDISPLAY_DISPLAYBENCH_H_
#define LIBS_NEWDISPLAY_DISPLAYBENCH_H_

#include <inttypes.h>

// YIPHOP_BENCH=1 (tests/bench.sh): what the display does, counted and
// timed, so that a change can be shown to do less work. The counts depend
// only on the session, not the machine; the times are wall-clock
// microseconds from the clock the platform sets.
namespace displayBench
{
extern bool enabled;

enum Stage
{
    kDisplay, // all display work (cDisplay::update and friends)
    kBuild,   // building controls' display lists, advancing animations
    kCompose, // composing changed boxes of the frame (includes kMeasure)
    kMeasure, // finding out what each changed control covers
    kRender,  // the platform rendering a new frame (display lists, if any)
    kPresent, // showing the changed boxes in the window
    kStageCount
};

extern uint64_t stageUs[kStageCount];
extern uint32_t stageCalls[kStageCount];

extern uint32_t listsBuilt;        // controls built into display lists
extern uint32_t framesComposed;    // compositions that drew something
extern uint32_t controlsDirect;    // controls drawn through Canvas
extern uint32_t controlsFromLists; // controls drawn from their lists
extern uint64_t pixelsComposed;    // area of the boxes composed and presented

typedef uint64_t (*Clock)();
void setClock(Clock clock);

// Times a stage, counting only the outermost of nested ones.
class Timed
{
  public:
    explicit Timed(Stage stage);
    ~Timed();

  private:
    Stage stage;
    uint64_t start;
    bool counted;
};
} // namespace displayBench

#endif // LIBS_NEWDISPLAY_DISPLAYBENCH_H_
