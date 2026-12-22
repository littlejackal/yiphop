#include "core/interface.h"
#include <inttypes.h>

//-----------------------------------------------------------------
//-------------------------|   POTS   |----------------------------
//-----------------------------------------------------------------
void onPotChange(uint8_t n, int16_t value)
{
    mtInterface.potChange(n, value);
}

//-----------------------------------------------------------------
//------------------------|   BUTTONS   |--------------------------
//-----------------------------------------------------------------
// 0 - release
// 1 - press
// 2 - hold
// 3 - double click
void onButtonPush(uint8_t n)
{
    mtInterface.buttonChange(n, buttonPress);
}

void onButtonRelease(uint8_t n)
{
    mtInterface.buttonChange(n, buttonRelease);
}

void onButtonHold(uint8_t n)
{
    mtInterface.buttonChange(n, buttonHold);
}

//-----------------------------------------------------------------
//------------------------|   PADS   |-----------------------------
//-----------------------------------------------------------------
void onPadPush(uint8_t n)
{
    mtInterface.padPressed(n, 0, 0, 0);
}

void onPadRelease(uint8_t n)
{
    mtInterface.padReleased(n);
}

void onPadHold(uint8_t n)
{
    mtInterface.padHold(n);
}

void onSDCardSlotChange(bool state)
{
    mtInterface.handleCardSlotAction(state);
}

