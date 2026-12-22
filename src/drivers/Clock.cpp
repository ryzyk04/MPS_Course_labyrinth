#include "drivers/Board.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

static_assert(F_CPU == 16000000UL, "Clock requires 16 MHz");

namespace {
// При делителе 64 один такт таймера длится 4 мкс, 250 тактов — 1 мс.
constexpr uint16_t TIMER_PRESCALER = 64;
constexpr uint8_t TIMER_COMPARE = F_CPU / TIMER_PRESCALER / 1000 - 1;

// Счётчик обновляется из обработчика прерывания Timer0.
volatile uint32_t ticks = 0;
}

ISR(TIMER0_COMPA_vect)
{
    // Каждое совпадение TCNT0 с OCR0A соответствует одной миллисекунде.
    ++ticks;
}

namespace Labyrinth {
namespace Hardware {

void beginClock()
{
    // Режим CTC: таймер считает до OCR0A, затем сбрасывается.
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00); // Делитель частоты 64.
    TCNT0 = 0;
    OCR0A = TIMER_COMPARE;

    // Сбрасываем старый флаг совпадения записью единицы и разрешаем прерывание.
    TIFR0 = (1 << OCF0A);
    TIMSK0 = (1 << OCIE0A);
}

uint32_t millis()
{
    uint32_t value;
    // Читаем 32-битный счётчик целиком: ISR может изменить его между байтами.
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        value = ticks;
    }
    return value;
}

} // namespace Hardware
} // namespace Labyrinth
