#ifndef INTERFACE_CORE_INTERFACEMENUPOPUP_H_
#define INTERFACE_CORE_INTERFACEMENUPOPUP_H_

#include <stddef.h>
#include "core/modulesBase.h"

#include <inttypes.h>

extern const uint8_t kMenuModulesCount;
extern const char* const kModuleNamesList[];


class InterfaceMenuPopup
{
  public:
    void initPopupsDisplayControls(){};
    void refreshColors(){};
    void showModulePopup(ModuleBase* sourceModule,
                         void (*switchModuleCallback)(uint8_t) = NULL){};
    void hideModulePopup(ModuleBase* modulePtr){};
    inline bool isPopupVisible() { return false; }
};


extern InterfaceMenuPopup mtMenuPopup;

#endif /* INTERFACE_CORE_INTERFACEMENUPOPUP_H_ */
