#pragma once

#include <stdint.h>

namespace Labyrinth {
namespace Hardware {

void beginBoard();
void beginClock();
uint32_t millis();
uint32_t micros();
uint8_t readButtons();
void setIndicators(uint8_t difficultyMask, bool alert);
void debugMove(uint8_t x, uint8_t y);

void beginMatrix();
void showFrame(const uint8_t rows[8]);

void beginTwi(uint8_t address);
void publishStatus(const uint8_t *packet);
bool takeCommand(uint8_t *packet);

} // namespace Hardware
} // namespace Labyrinth
