#include <inttypes.h>
#include "interfaceMenuPopup.h"
#include "core/interface.h"
#include "mtStructs.h"

InterfaceMenuPopup mtMenuPopup;

const uint8_t kMenuModulesCount = 11;
const char* const kModuleNamesList[kMenuModulesCount] = { "Pattern",
                                                          "Instrument Parameters",
                                                          "Sample Playback",
                                                          "Master",
                                                          "Song",
                                                          "Sample Loader",
                                                          "File",
                                                          "Config",
                                                          "Perform",
                                                          "Sample Editor",
                                                          "Sample Recorder" };

