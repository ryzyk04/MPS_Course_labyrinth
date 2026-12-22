#include "drivers/Board.h"
#include "drivers/Pins.h"
#include "Config.h"

#include <avr/io.h>

namespace Labyrinth {
namespace Hardware {
namespace {

void debugByte(uint8_t value)
{
    // Ждём освобождения буфера передатчика UART и записываем в него байт.
    while (!(UCSR0A & (1 << UDRE0))) {}
    UDR0 = value;
}

void debugText(const char *text)
{
    // Передаём строку в UART до завершающего нулевого символа.
    while (*text) {
        debugByte(*text++);
    }
}

} // namespace

void beginBoard()
{
    // D2..D5 — входы кнопок с внутренней подтяжкой к питанию.
    DDRD &= ~Pins::BUTTONS;
    PORTD |= Pins::BUTTONS;

    // D7 — выход красного светодиода ошибки. После запуска светодиод погашен.
    PORTD &= ~Pins::ALERT_LED;
    DDRD |= Pins::ALERT_LED;

    // MAX7219: D8 — DIN, D9 — CS, D10 — CLK.
    // Перед настройкой выводов устанавливаем CS в 1, DIN и CLK в 0.
    PORTB = (PORTB & ~Pins::MATRIX_PINS) | Pins::MATRIX_CS;
    DDRB |= Pins::MATRIX_PINS;

    // UART для отладки: обычная скорость, 9600 бод при 16 МГц.
    // Делитель UBRR = 16 000 000 / (16 * 9600) - 1 = 103.
    UCSR0A = 0;
    UBRR0H = 0;
    UBRR0L = 103;

    // Разрешаем передачу в асинхронном режиме: 8 бит, без чётности, 1 стоп-бит.
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

uint8_t readButtons()
{
    // Нажатая кнопка даёт 0 на входе. Инвертируем входы и выделяем четыре бита.
    // Сдвиг переносит кнопки PD2..PD5 в биты 0..3 результата.
    return (~PIND & Pins::BUTTONS) >> PD2;
}

void setAlert(bool alert)
{
    // Высокий уровень на D7 включает красный светодиод, низкий выключает.
    if (alert) {
        PORTD |= Pins::ALERT_LED;
    } else {
        PORTD &= ~Pins::ALERT_LED;
    }
}

uint32_t randomStartupValue()
{
    // Свободные входы A0..A3 оставляем в высокоимпедансном состоянии.
    DDRC &= ~Pins::RANDOM_INPUTS;
    PORTC &= ~Pins::RANDOM_INPUTS;

    // Включаем АЦП с опорным напряжением AVcc и делителем частоты 128.
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    // Смешиваем 32 измерения аналоговых входов и текущее значение таймера.
    uint32_t randomValue = 2166136261UL;
    for (uint8_t sample = 0; sample < 32; ++sample) {
        ADMUX = (1 << REFS0) | (sample % 4);
        ADCSRA |= (1 << ADSC);
        while (ADCSRA & (1 << ADSC)) {}
        randomValue ^= (uint32_t(ADC) << 8) | TCNT0;
        randomValue *= 16777619UL;
    }

    // После получения случайного числа отключаем АЦП.
    ADCSRA = 0;
    return randomValue;
}

void debugRound(uint16_t seed, uint8_t difficulty)
{
    // Сид всегда содержит четыре цифры, включая начальные нули.
    debugText("seed=");
    for (uint16_t place = 1000; place > 0; place /= 10) {
        debugByte('0' + (seed / place) % 10);
    }

    // Допустимая сложность кодируется одной цифрой от 0 до 2.
    debugText(" difficulty=");
    debugByte('0' + difficulty);
    debugText("\r\n");
}

void debugMove(uint8_t x, uint8_t y)
{
    // Вывод координат разрешается настройкой DEBUG_MOVES в Config.h.
    if (!Config::DEBUG_MOVES) {
        return;
    }

    // Передаём координаты в текстовом виде, например x=3 y=5, затем перевод строки.
    debugByte('x'); debugByte('='); debugByte('0' + x);
    debugByte(' '); debugByte('y'); debugByte('='); debugByte('0' + y);
    debugByte('\r'); debugByte('\n');
}

} // namespace Hardware
} // namespace Labyrinth
