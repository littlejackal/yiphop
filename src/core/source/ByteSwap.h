#ifndef SOURCE_BYTESWAP_H_
#define SOURCE_BYTESWAP_H_

// The Tracker's files are little-endian images of its structs. On a
// big-endian host (IRIX on MIPS) their 16-, 32- and 64-bit fields are
// swapped as they are read and before they are written. On a little-endian
// host every function here does nothing.
//
// The fields to swap are listed in ByteSwapTables.cpp, which
// tools/genswap.py writes from the structs' layouts.

#include "Platform.h"
#include "cpp98.h"

#include <inttypes.h>
#include <stddef.h>

struct ByteSwapRun
{
    uint32_t offset; // of the first field
    uint8_t size;    // of each field: 2, 4 or 8
    uint16_t count;  // fields in a row
};

struct ByteSwapLayoutInfo
{
    const ByteSwapRun* runs;
    uint16_t runCount;
    uint32_t size; // of the struct
};

enum ByteSwapLayout
{
    kSwapProjectFile,    // strProjectFile
    kSwapInstrumentFile, // strInstrumentFile
    kSwapPattern,        // Sequencer::strPattern
    kSwapLayoutCount
};

extern const ByteSwapLayoutInfo kByteSwapLayouts[kSwapLayoutCount];

inline bool hostIsBigEndian()
{
    const uint16_t one = 1;
    return *reinterpret_cast<const uint8_t*>(&one) == 0;
}

inline uint16_t swap16(uint16_t v)
{
    return static_cast<uint16_t>((v >> 8) | (v << 8));
}

inline uint32_t swap32(uint32_t v)
{
    return (v >> 24) | ((v >> 8) & 0xff00u) | ((v << 8) & 0xff0000u) | (v << 24);
}

// Between little-endian (file) and host order; the same in both directions.
inline uint16_t littleEndian16(uint16_t v)
{
    return hostIsBigEndian() ? swap16(v) : v;
}

inline uint32_t littleEndian32(uint32_t v)
{
    return hostIsBigEndian() ? swap32(v) : v;
}

// Swaps the fields of a struct image between file and host order, in place.
// Only fields that lie wholly within the first len bytes are touched, so a
// shorter file of an older version gets its common leading part swapped.
void swapFileStruct(ByteSwapLayout layout, void* data, size_t len);

// The same, restricted to fields that begin at or after from.
void swapFileStructRange(ByteSwapLayout layout, void* data, size_t from, size_t len);

// The 16-byte header every project, instrument and pattern file starts with.
void swapFileHeader(void* data);

// A pattern file as read: its header and tempo fields, which every version
// shares, and the CRC in its last four bytes. The steps are bytes.
void swapPatternFile(void* data, size_t fileSize);

// 16-bit PCM between file (little-endian) and host order, in place. The
// samples the audio engine plays from memory are in host order.
void swapSamples16(void* data, size_t bytes);

// readFile and writeFile for 16-bit PCM. Writing swaps a copy, so the data
// stays as it is; reading swaps what it read. Keep sizes even.
int32_t readSamples16(FileSystem* fileSystem, void* dest, size_t bytes, FileSystem::FileHandle file);
int32_t writeSamples16(FileSystem* fileSystem,
                       const void* data,
                       size_t bytes,
                       FileSystem::FileHandle file);

#endif /* SOURCE_BYTESWAP_H_ */
