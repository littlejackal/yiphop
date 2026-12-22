#ifndef OEMDATA_H_
#define OEMDATA_H_

// The files of oem-data/ (the Tracker's System folder), built into the
// binary by src/tools/generate_oem_data.cpp (OemData.cpp), and the code
// that writes them to a data folder.

#include <string>

struct OemFile
{
    const char* path; // relative to the data folder, e.g. "System/info.txt"
    const unsigned char* data;
    unsigned size;
};

extern const char* const kOemDirs[]; // folders to create, 0 at the end
extern const OemFile kOemFiles[];    // { 0, 0, 0 } at the end

// Set up the data folder at start: create it if it does not exist (with
// Projects/ and Samples/), and write System/ when its version.txt is missing
// or older than the built-in one. Files the user added to System/ stay.
// False when the folder cannot be created or written.
bool hostSetUpDataFolder(const std::string& dataDir);

#endif /* OEMDATA_H_ */
