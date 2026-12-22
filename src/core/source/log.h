#ifndef SOURCE_LOG_H_
#define SOURCE_LOG_H_

extern void _debuglog(const char* msg);
extern void _debuglogf(const char* format, ...);

// Print msg to a debug console/log. ENABLE_LOG turns logging on without the
// rest of what DEBUG changes (optimization level, boot behavior).
#if defined(DEBUG) || defined(ENABLE_LOG)
#define LOG(msg) (_debuglog(msg))
#define LOGF     _debuglogf
#else
// C++98 has no variadic macros, so disabled LOGF calls an empty function
// (its arguments are still evaluated).
inline void _debuglogfDisabled(const char* format, ...) { (void)format; }
#define LOG(msg)
#define LOGF _debuglogfDisabled
#endif

#endif /* SOURCE_LOG_H_ */
