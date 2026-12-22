
#ifndef INTERFACE_CONFIGEDITOR_CONFIGMENU_H_
#define INTERFACE_CONFIGEDITOR_CONFIGMENU_H_

#include <inttypes.h>
#include "configEditor/configMenuDefs.h"
#include "util_math.h"

#include <cstdio>
#include <vector>

class cMenuGroup;
class cMenuItem;

class cMenuBase
{
  protected:
    cMenuBase(menu_t menu_type)
      : type(menu_type)
    {
    }
    menu_t type;

    friend class cMenuGroup;
    friend class cMenuItem;
};

typedef cMenuBase* hMenuItem;

class cMenuGroup : public cMenuBase
{
  public:
    cMenuGroup(cMenuGroup& parent, const char* name)
      : cMenuBase(menuTypeGroup)
      , parentMenu(&parent)
      , groupName(name)
      , selectedItem(0)
      , slot(0)
    {
        if (&parent != this)
        {
            slot = parent.addChild(this, name);
        }
    }

    ~cMenuGroup() {}

    cMenuGroup* getSelChild() { return (cMenuGroup*)childs[selectedItem]; }

    uint8_t getCount() const { return static_cast<uint8_t>(childs.size()); }

    char** getNames() { return childsNames.empty() ? NULL : &childsNames[0]; }

    char** getValues()
    {
        reloadValues();
        return childsValues.empty() ? NULL : &childsValues[0];
    }

    uint8_t getSelectedItem() { return selectedItem; }

    uint8_t addChild(hMenuItem child, const char* name)
    {
        uint8_t nextSlot = static_cast<uint8_t>(childs.size());
        childs.push_back(child);
        childsNames.push_back(const_cast<char*>(name));
        childsValues.push_back(NULL);
        return nextSlot;
    }

    // yiphop: takes an item out of the menu (one the host cannot offer).
    void removeChild(hMenuItem child)
    {
        for (size_t i = 0; i < childs.size(); i++)
        {
            if (childs[i] == child)
            {
                childs.erase(childs.begin() + i);
                childsNames.erase(childsNames.begin() + i);
                childsValues.erase(childsValues.begin() + i);
                if (selectedItem >= childs.size() && selectedItem > 0)
                    selectedItem--;
                return;
            }
        }
    }

    void reloadValues();

    void executeItem();

    int getSlot() { return slot; }

  private:
    cMenuGroup* parentMenu;
    std::vector<hMenuItem> childs;
    std::vector<char*> childsNames;
    std::vector<char*> childsValues;
    const char* groupName;

    uint8_t selectedItem;
    uint8_t slot;

    friend class cMenuItem;
    friend class cConfigEditor;
};

class cMenuItem : public cMenuBase
{
  public:
    cMenuItem(cMenuGroup& parent,
              const char* name,
              const char* desctription,
              menu_item_t type,
              const void* setupPtr)
      : cMenuBase(menuTypeItem)
      , itemName(name)
      , itemDesc(desctription)
      , itemType(type)
      , itemSetup(setupPtr)
      , ptrValueText(itemType == menuItemTypeValueU8 || itemType == menuTypeItemListValues
                       ? new char[kTempValueTextLen + 1]
                       : NULL)
    {
        parent.addChild(this, name);
        valueEditState = 0;

        // safe check
        switch (itemType)
        {
            case menuTypeItemListText:
            {
                *((strItemTypeListText*)itemSetup)->value =
                  clamp<uint8_t>(*((strItemTypeListText*)itemSetup)->value,
                                 0,
                                 (((strItemTypeListText*)itemSetup)->count) - 1);
                break;
            }
            case menuTypeItemListTextWithAction:
            {
                *((strItemTypeListTextWithAction*)itemSetup)->value =
                  clamp<uint8_t>(*((strItemTypeListTextWithAction*)itemSetup)->value,
                                 0,
                                 (((strItemTypeListTextWithAction*)itemSetup)->count) - 1);
                break;
            }
            case menuTypeItemLabel:
            {
                if (((strItemTypeLabel*)itemSetup)->text == NULL)
                {
                    ((strItemTypeLabel*)itemSetup)->text = ptrEmptyName;
                }
                break;
            }
            case menuTypeItemLabelPtr:
            {
                if (((strItemTypeLabelPtr*)itemSetup)->text == NULL)
                {
                    ((strItemTypeLabelPtr*)itemSetup)->text = (const char**)&ptrEmptyName;
                }
                break;
            }
            default: break;
        }
    }

    ~cMenuItem() {}

    char* getValue()
    {
        switch (itemType)
        {
            case menuItemTypeValueU8:
            {
                snprintf(ptrValueText,
                         kTempValueTextLen,
                         "%d",
                         *((strItemTypeValue8*)itemSetup)->value +
                           ((strItemTypeValue8*)itemSetup)->dev);
                return ptrValueText;
            }
            case menuTypeItemListValues:
            {
                snprintf(ptrValueText,
                         kTempValueTextLen,
                         "%d",
                         *((strItemTypeValue8*)itemSetup)->value +
                           ((strItemTypeValue8*)itemSetup)->dev);
                return ptrValueText;
            }
            case menuTypeItemListText:
            {
                const strItemTypeListText* setup = (const strItemTypeListText*)itemSetup;
                if (setup != NULL && setup->ptrText != NULL && setup->value != NULL &&
                    *setup->value < setup->count && setup->ptrText[*setup->value] != NULL)
                {
                    return (char*)setup->ptrText[*setup->value];
                }
                return (char*)ptrEmptyName;
            }
            case menuTypeItemListTextWithAction:
            {
                const strItemTypeListTextWithAction* setup = (const strItemTypeListTextWithAction*)itemSetup;
                if (setup != NULL && setup->ptrText != NULL && setup->value != NULL &&
                    *setup->value < setup->count && setup->ptrText[*setup->value] != NULL)
                {
                    return (char*)setup->ptrText[*setup->value];
                }
                return (char*)ptrEmptyName;
            }
            case menuTypeItemLabel: return (char*)((strItemTypeLabel*)itemSetup)->text;
            case menuTypeItemLabelPtr: return (char*)*(((strItemTypeLabelPtr*)itemSetup)->text);

            case menuItemTypeEmpty:
            case menuTypeItemActionButton: return (char*)ptrEmptyName;
        }
        return (char*)ptrEmptyName;
    }

    menu_item_t getItemType() { return itemType; }

    const void* getItemSetup() { return itemSetup; }

    uint8_t getValueEditState() { return valueEditState; }

    void resetValueEditState() { valueEditState = 0; }

  private:
    const char* itemName;
    const char* itemDesc;
    menu_item_t itemType;
    const void* itemSetup;

    static const uint8_t kTempValueTextLen = 5;
    char* ptrValueText;

    uint8_t valueEditState;

    friend class cMenuGroup;
};

// yiphop: hides Config > System > Volume affects, for hosts whose audio
// has no system output level (the volume then always scales yiphop's own).
void configMenuHideVolumeTarget();

// yiphop: the MIDI devices and ports there are now (yiphopMidi.h).
void refreshMidiMenuOptions();

#endif /* INTERFACE_CONFIGEDITOR_CONFIGMENU_H_ */
