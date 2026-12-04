#include "drivers/Board.h"
#include "Config.h"

#include <avr/io.h>
#include <avr/interrupt.h>

static_assert(F_CPU == 16000000UL, "WS2812 timing requires 16 MHz");

namespace {

// Каждый бит занимает 20 тактов. HIGH: 5 тактов для 0, 11 для 1.
// Для TWI задержка ISR безопасна: аппаратный slave удерживает SCL до обработки.
#define PIXEL_BIT(bit) \
    "out %[port], %[high]\n\t" \
    "nop\n\tnop\n\tnop\n\t" \
    "sbrs %[value], " #bit "\n\t" \
    "out %[port], %[low]\n\t" \
    "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
    "out %[port], %[low]\n\t"

#define PADDING "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t"

void transmit(const uint8_t *data, uint8_t remaining, uint8_t high, uint8_t low)
{
    uint8_t value;
    asm volatile(
        "ld %[value], Z+\n\t"
        "1:\n\t"
        PIXEL_BIT(7) PADDING
        PIXEL_BIT(6) PADDING
        PIXEL_BIT(5) PADDING
        PIXEL_BIT(4) PADDING
        PIXEL_BIT(3) PADDING
        PIXEL_BIT(2) PADDING
        PIXEL_BIT(1) PADDING
        PIXEL_BIT(0)
        // 8 тактов до следующего бита: nop+nop+dec+breq+ld+rjmp.
        "nop\n\tnop\n\t"
        "dec %[remaining]\n\t"
        "breq 2f\n\t"
        "ld %[value], Z+\n\t"
        "rjmp 1b\n\t"
        "2:\n\t"
        : [data] "+&z" (data), [remaining] "+&r" (remaining), [value] "=&r" (value)
        : [port] "I" (_SFR_IO_ADDR(PORTD)),
          [high] "r" (high), [low] "r" (low)
        : "memory", "cc"
    );
}

#undef PIXEL_BIT
#undef PADDING

} // namespace

namespace Labyrinth {
namespace Hardware {

void setAlert(bool alert)
{
    static bool initialized = false;
    static bool shown = false;
    static uint32_t lastSent = 0;
    if (initialized && shown == alert) {
        return;
    }
    if (uint32_t(micros() - lastSent) < Config::LED_RESET_US) {
        return;
    }

    const uint8_t data[3] = {0, uint8_t(alert ? Config::ALERT_BRIGHTNESS : 0), 0};
    const uint8_t saved = SREG;
    cli();
    const uint8_t low = PORTD & uint8_t(~_BV(PD7));
    transmit(data, sizeof(data), low | _BV(PD7), low);
    SREG = saved;
    lastSent = micros();
    shown = alert;
    initialized = true;
}

} // namespace Hardware
} // namespace Labyrinth
