#pragma once

#include <stdint.h>

namespace Labyrinth {
namespace Config {

// В автономной сборке параметры задания генерируются при включении платы.
#ifdef LABYRINTH_STANDALONE
constexpr bool STANDALONE = true;
#else
constexpr bool STANDALONE = false;
#endif

// Игровые интервалы в миллисекундах.
// Длительность вспышки ошибки, интервал переключения финиша и параметры анимации победы.
constexpr uint16_t ALERT_MS = 100;
constexpr uint16_t FINISH_BLINK_MS = 300;
constexpr uint16_t WIN_FLASH_MS = 200;
constexpr uint8_t WIN_FLASH_COUNT = 4;

// Время стабильного сигнала при нажатии и отпускании кнопки.
constexpr uint16_t BUTTON_DEBOUNCE_MS = 50;

// false скрывает финиш и отключает победу, как в исходной прошивке.
constexpr bool SHOW_FINISH = true;

// Настройки светодиодной индикации и отладочного вывода.
constexpr uint8_t MATRIX_BRIGHTNESS = 4; // MAX7219, 0..15.
constexpr bool DEBUG_MOVES = false;    // Координаты игрока в UART.

// Проверяем допустимость основных параметров на этапе компиляции.
static_assert(MATRIX_BRIGHTNESS <= 15, "MAX7219 brightness must be 0..15");
static_assert(FINISH_BLINK_MS && WIN_FLASH_MS && WIN_FLASH_COUNT,
              "Animation intervals must be positive");
static_assert(BUTTON_DEBOUNCE_MS > 0, "Button debounce interval must be positive");

} // namespace Config
} // namespace Labyrinth
