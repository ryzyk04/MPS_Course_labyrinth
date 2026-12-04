#pragma once

#include <stdint.h>

namespace Labyrinth {
namespace Config {

// Игровые интервалы в миллисекундах.
constexpr uint16_t ALERT_MS = 100;
constexpr uint16_t FINISH_BLINK_MS = 300;
constexpr uint16_t WIN_FLASH_MS = 200;
constexpr uint8_t WIN_FLASH_COUNT = 4;
constexpr uint16_t REPEAT_DELAY_MS = 250;
constexpr uint16_t REPEAT_RATE_MS = 150;

// false скрывает финиш и отключает победу, как в исходной прошивке.
constexpr bool SHOW_FINISH = true;
constexpr uint8_t MATRIX_BRIGHTNESS = 4; // MAX7219, 0..15.
constexpr uint8_t ALERT_BRIGHTNESS = 60; // Красный канал WS2812, 0..255.
constexpr uint16_t LED_RESET_US = 300;
constexpr bool DEBUG_MOVES = false;

static_assert(MATRIX_BRIGHTNESS <= 15, "MAX7219 brightness must be 0..15");
static_assert(FINISH_BLINK_MS && WIN_FLASH_MS && WIN_FLASH_COUNT,
              "Animation intervals must be positive");
static_assert(REPEAT_RATE_MS, "Repeat interval must be positive");

} // namespace Config
} // namespace Labyrinth
