#pragma once

#include <stdint.h>

namespace Labyrinth {
namespace Hardware {

void beginBoard();
void beginClock();
uint32_t millis();
uint32_t micros();
uint8_t readButtons();
// Один WS2812 на D7: красный при столкновении, иначе выключен.
void setAlert(bool alert);
void debugMove(uint8_t x, uint8_t y);

void beginMatrix();
void showFrame(const uint8_t rows[8]);

void prepareTwi();

} // namespace Hardware
} // namespace Labyrinth
