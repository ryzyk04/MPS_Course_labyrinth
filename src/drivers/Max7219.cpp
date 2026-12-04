#include "drivers/Board.h"
#include "Config.h"

#include <avr/io.h>

namespace {

void shift(uint8_t value)
{
    for (uint8_t i = 0; i < 8; ++i) {
        PORTB &= uint8_t(~_BV(PB2));
        if (value & 0x80) {
            PORTB |= _BV(PB0);
        } else {
            PORTB &= uint8_t(~_BV(PB0));
        }
        // Программная передача позволяет сгруппировать выводы на D8..D10.
        PORTB |= _BV(PB2);
        value <<= 1;
    }
    PORTB &= uint8_t(~_BV(PB2));
}

void send(uint8_t address, uint8_t value)
{
    PORTB &= uint8_t(~_BV(PB1));
    shift(address);
    shift(value);
    PORTB |= _BV(PB1);
}

} // namespace

namespace Labyrinth {
namespace Hardware {

void beginMatrix()
{
    send(0x0F, 0); // Display test выключен.
    send(0x09, 0); // Без декодирования цифр.
    send(0x0B, 7); // Все восемь строк.
    send(0x0A, Config::MATRIX_BRIGHTNESS);
    send(0x0C, 1); // Выход из shutdown.
}

void showFrame(const uint8_t rows[8])
{
    if (!rows) {
        return;
    }
    for (uint8_t row = 0; row < 8; ++row) {
        send(row + 1, rows[row]);
    }
}

} // namespace Hardware
} // namespace Labyrinth
