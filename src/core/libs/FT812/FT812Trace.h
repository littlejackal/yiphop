#ifndef LIBS_FT812_FT812TRACE_H_
#define LIBS_FT812_FT812TRACE_H_

#include <inttypes.h>

// YIPHOP_FT812=1: count every API_* call and print, at exit, how many
// each control made (M4: what still draws through FT812 display lists, on
// the way to drawing everything through Canvas). Calls are put down to the
// control being built (setOwner), or to "no control".
namespace ft812Trace
{
extern bool enabled;
// API_* calls made, counted whether or not enabled (YIPHOP_BENCH).
extern uint32_t total;

void call(const char* function);
// The control whose display list is being built; kNoOwner after it.
const int kNoOwner = -1;
void setOwner(int control);
// Names for the summary, indexed by control id.
void setOwnerNames(const char* const* names, int count);
} // namespace ft812Trace

#define FT812_TRACE(function)                                                                      \
    do                                                                                             \
    {                                                                                              \
        ft812Trace::total++;                                                                       \
        if (ft812Trace::enabled)                                                                   \
            ft812Trace::call(function);                                                            \
    } while (0)

#endif // LIBS_FT812_FT812TRACE_H_
