#pragma once

#include <stdint.h>

namespace Labyrinth {
namespace Hardware {

// Настройка GPIO и отладочного UART.
void beginBoard();

// Системное время, отсчитываемое Timer0.
void beginClock();
uint32_t millis();

// Биты 0..3 результата: вверх, вниз, влево, вправо. Единица означает нажатие.
uint8_t readButtons();
// Случайное число из измерений шума свободных аналоговых входов.
uint32_t randomStartupValue();
// Включает или выключает красный светодиод ошибки на D7.
void setAlert(bool alert);
// Вывод параметров задания и координат в отладочный UART.
void debugRound(uint16_t seed, uint8_t difficulty);
void debugMove(uint8_t x, uint8_t y);

// Инициализация MAX7219 и передача восьми строк изображения.
void beginMatrix();
void showFrame(const uint8_t rows[8]);

// Настройка выводов SDA и SCL перед запуском аппаратного TWI.
void prepareTwi();

} // namespace Hardware
} // namespace Labyrinth
