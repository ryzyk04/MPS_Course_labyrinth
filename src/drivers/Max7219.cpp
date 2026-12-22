#include "drivers/Board.h"
#include "drivers/Pins.h"
#include "Config.h"

#include <avr/io.h>

namespace Labyrinth {
namespace Hardware {
namespace {

// Адреса управляющих регистров внешней микросхемы MAX7219.
constexpr uint8_t REG_DECODE_MODE = 0x09;
constexpr uint8_t REG_INTENSITY = 0x0A;
constexpr uint8_t REG_SCAN_LIMIT = 0x0B;
constexpr uint8_t REG_SHUTDOWN = 0x0C;
constexpr uint8_t REG_DISPLAY_TEST = 0x0F;
constexpr uint8_t MOST_SIGNIFICANT_BIT = (1 << 7);
constexpr uint8_t MATRIX_ROWS = 8;

void shift(uint8_t value)
{
    // Передаём байт старшим битом вперёд через GPIO на D8..D10.
    for (uint8_t i = 0; i < 8; ++i) {
        PORTB &= ~Pins::MATRIX_CLK;
        if (value & MOST_SIGNIFICANT_BIT) {
            PORTB |= Pins::MATRIX_DIN;
        } else {
            PORTB &= ~Pins::MATRIX_DIN;
        }
        // MAX7219 считывает DIN по нарастающему фронту CLK.
        PORTB |= Pins::MATRIX_CLK;
        value <<= 1;
    }
    PORTB &= ~Pins::MATRIX_CLK;
}

void send(uint8_t address, uint8_t value)
{
    // При CS=0 передаём 16 бит: адрес регистра и значение.
    PORTB &= ~Pins::MATRIX_CS;
    shift(address);
    shift(value);
    // Нарастающий фронт CS записывает полученное значение в регистр.
    PORTB |= Pins::MATRIX_CS;
}

} // namespace

void beginMatrix()
{
    // Настройка матричного режима: управляем каждым светодиодом отдельным битом.
    send(REG_DISPLAY_TEST, 0); // Выключаем тест всех светодиодов.
    send(REG_DECODE_MODE, 0);  // Отключаем декодирование цифр.
    send(REG_SCAN_LIMIT, MATRIX_ROWS - 1);
    send(REG_INTENSITY, Config::MATRIX_BRIGHTNESS);
    send(REG_SHUTDOWN, 1);     // Включаем нормальную работу матрицы.
}

void showFrame(const uint8_t rows[8])
{
    if (!rows) {
        return;
    }
    // Регистры строк MAX7219 имеют адреса 1..8, каждый содержит восемь пикселей.
    for (uint8_t row = 0; row < MATRIX_ROWS; ++row) {
        send(row + 1, rows[row]);
    }
}

} // namespace Hardware
} // namespace Labyrinth
