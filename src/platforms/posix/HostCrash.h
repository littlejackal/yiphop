#ifndef HOSTCRASH_H_
#define HOSTCRASH_H_

// Crash reports for testers. hostCrashInstall() raises the core-file limit
// as far as allowed and catches SIGSEGV, SIGBUS, SIGILL, SIGFPE and SIGABRT:
// the handler writes Logs/crash-TIME.txt (signal, address, version,
// the last log lines, where the core goes), says so on stderr, then lets
// the signal kill the process so the system writes a core file.
//
// about: the version and build lines, copied now (the handler cannot
// format them safely).
void hostCrashInstall(const char* about);

#endif /* HOSTCRASH_H_ */
