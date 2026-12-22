#include "drivers/Board.h"
#include "drivers/Pins.h"

#include <avr/io.h>

namespace Labyrinth {
namespace Hardware {

void prepareTwi()
{
    // SDA и SCL оставляем входами с подтяжкой до запуска аппаратного TWI.
    DDRC &= ~Pins::TWI_PINS;
    PORTC |= Pins::TWI_PINS;
}

} // namespace Hardware
} // namespace Labyrinth
