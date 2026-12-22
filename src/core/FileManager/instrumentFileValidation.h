#ifndef FILEMANAGER_INSTRUMENTFILEVALIDATION_H_
#define FILEMANAGER_INSTRUMENTFILEVALIDATION_H_

#include <stddef.h>
#include <inttypes.h>

namespace InstrumentFileValidation
{
struct Result
{
    Result() : instrumentSize(0), dataOffset(0), hasCrc(false) {}

    uint16_t instrumentSize;
    uint32_t dataOffset;
    bool hasCrc;
};

bool validate(const uint8_t* data,
              uint32_t loadedSize,
              uint32_t fileSize,
              uint16_t currentInstrumentSize,
              uint8_t currentFileVersion,
              Result& result);
}

#endif /* FILEMANAGER_INSTRUMENTFILEVALIDATION_H_ */
