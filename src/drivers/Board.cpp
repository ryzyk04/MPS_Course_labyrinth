#include "drivers/Board.h"
#include "Config.h"

#include <avr/io.h>

namespace Labyrinth {
namespace Hardware {
namespace {

void debugByte(uint8_t value)
{
    while (!(UCSR0A & _BV(UDRE0))) {}
    UDR0 = value;
}

} // namespace

void beginBoard()
{
    DDRD &= uint8_t(~0x3C); // D2..D5 — кнопки с подтяжками.
    PORTD |= 0x3C;
    DDRD |= _BV(PD6) | _BV(PD7);
    PORTD &= uint8_t(~(_BV(PD6) | _BV(PD7)));

    // D8 — сложность, D12 — столкновение. D10/D11/D13 — MAX7219.
    PORTB = (PORTB & uint8_t(~0x3D)) | _BV(PB2);
    DDRB |= 0x3D;
    setIndicators(0, false);

    UCSR0A = 0;
    UBRR0H = 0;
    UBRR0L = 103; // 9600 бод, 16 МГц.
    UCSR0B = _BV(TXEN0);
    UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
}

uint8_t readButtons()
{
    return uint8_t((~PIND >> 2) & 0x0F);
}

void setIndicators(uint8_t difficultyMask, bool alert)
{
    const uint8_t portD = ((difficultyMask & 1) ? _BV(PD6) : 0) |
                          ((difficultyMask & 2) ? _BV(PD7) : 0);
    const uint8_t portB = ((difficultyMask & 4) ? _BV(PB0) : 0) |
                          (alert ? _BV(PB4) : 0);
    PORTD = (PORTD & uint8_t(~(_BV(PD6) | _BV(PD7)))) | portD;
    PORTB = (PORTB & uint8_t(~(_BV(PB0) | _BV(PB4)))) | portB;
}

void debugMove(uint8_t x, uint8_t y)
{
    if (!Config::DEBUG_MOVES) {
        return;
    }
    debugByte('x'); debugByte('='); debugByte('0' + x);
    debugByte(' '); debugByte('y'); debugByte('='); debugByte('0' + y);
    debugByte('\r'); debugByte('\n');
}

} // namespace Hardware
} // namespace Labyrinth
