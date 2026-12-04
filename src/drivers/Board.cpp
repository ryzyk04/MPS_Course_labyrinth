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
    PORTD &= uint8_t(~_BV(PD7));
    DDRD |= _BV(PD7); // D7 — DIN одного WS2812 ошибки.

    // MAX7219: D8 — DIN, D9 — CS, D10 — CLK.
    PORTB = (PORTB & uint8_t(~0x07)) | _BV(PB1);
    DDRB |= 0x07;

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
