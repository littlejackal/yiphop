#include <inttypes.h>
#include "core/interface.h"
#include "core/interfacePopups.h"

#include "Platform.h"


//=======================================================================
void Interface::potChange(uint8_t n, int16_t value)
{
    ip->processPotsInput(n, value);
}

//=======================================================================
void Interface::buttonChange(uint8_t n, uint8_t value)
{

    if (value == buttonHold &&
        ((n >= 25 && n <= 27) || (n >= 30 && n <= 32) || n == interfaceButtonMiniMiddle))
    {
        ip->processButtonsInput(n, buttonPress);
    }
    else
    {
        ip->processButtonsInput(n, value);
    }
}

//=======================================================================
//=======================================================================
void Interface::padPressed(uint8_t n, int8_t, int8_t, uint8_t velo)
{
    ip->processPadsInput(n, 1, velo);
}

//=======================================================================
void Interface::padReleased(uint8_t n)
{
    ip->processPadsInput(n, 0, 0);
}

//=======================================================================
void Interface::padHold(uint8_t n)
{
    ip->processPadsInput(n, 2, 0);
}

//=======================================================================

void Interface::initSpecialMiniTrackerButtons()
{
}
