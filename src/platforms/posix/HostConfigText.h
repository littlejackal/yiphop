#ifndef HOST_CONFIG_TEXT_H_
#define HOST_CONFIG_TEXT_H_

#include <inttypes.h>
#include <string>

// The settings as plain text: one "section.field =
// values" line per field of strMtConfig, read from and written to the
// image of the emulated EEPROM the core keeps them in (the struct at
// address 0, each field in the host's byte order). The header's id and
// sizes, and padding, are not written: they follow from the struct.
//
// The text file is the only settings file yiphop keeps. The image exists
// only in memory, for the core's readConfig() and saveConfig().

// An image readConfig() accepts, holding the defaults (resetConfig()), to
// apply a settings text to. mtConfig is left as it was.
void configDefaultImage(uint8_t* image, uint32_t size);

// The text for the fields in image.
std::string configTextFormat(const uint8_t* image);

// Sets the fields named in text in image; others are left as they are.
// Unknown names and malformed lines are counted in bad (may be 0).
void configTextApply(const char* text, uint8_t* image, int* bad);

// The value of a line of yiphop's own ("folders.NAME = value", not part of
// the Tracker's struct), or fallback if there is none.
std::string configTextString(const char* text, const char* name, const std::string& fallback);

// Logs every difference between image and text: a field whose line is
// missing, or whose value differs, and unknown or malformed lines.
// Returns the number of differences.
int configTextCompare(const uint8_t* image, const char* text);

#endif
