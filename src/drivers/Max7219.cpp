#include "drivers/Board.h"
#include "Config.h"

#include <avr/io.h>

namespace {

void shift(uint8_t value)
{
    for (uint8_t i = 0; i < 8; ++i) {
        PORTB &= uint8_t(~_BV(PB5));
        if (value & 0x80) {
            PORTB |= _BV(PB3);
        } else {
            PORTB &= uint8_t(~_BV(PB3));
        }
        // Обычный GPIO сохраняет D12 для LED, аппаратный SPI не занимает MISO.
        PORTB |= _BV(PB5);
        value <<= 1;
    }
    PORTB &= uint8_t(~_BV(PB5));
}

void send(uint8_t address, uint8_t value)
{
    PORTB &= uint8_t(~_BV(PB2));
    shift(address);
    shift(value);
    PORTB |= _BV(PB2);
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
