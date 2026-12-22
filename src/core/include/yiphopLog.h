#ifndef YIPHOP_LOG_H_
#define YIPHOP_LOG_H_

// yiphop's log: each line goes to stderr and, once yiphopLogOpen() has run,
// to DATA/Logs/yiphop.log (the run before is kept as yiphop.log.1).
// The file gets a time stamp (seconds since start) on each line and stops
// growing at a few MB. Safe from any thread. Write whole lines: a missing
// "\n" is added.
void yiphopLog(const char* format, ...)
#if defined(__GNUC__)
  __attribute__((format(printf, 1, 2)))
#endif
  ;

// Open the log in dataDir (creating Logs/). False if it cannot be
// written; lines then go to stderr only.
bool yiphopLogOpen(const char* dataDir);
void yiphopLogClose();

// The log folder ("" before yiphopLogOpen), for crash reports.
const char* yiphopLogDir();

// For the crash handler, which may not take locks or allocate: copy the
// last lines logged (oldest first) into buf, at most size bytes, and
// return the number of bytes.
int yiphopLogRecent(char* buf, int size);

#endif /* YIPHOP_LOG_H_ */
