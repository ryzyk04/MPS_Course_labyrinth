#include "MockBoard.h"
#include "drivers/Board.h"

#include <algorithm>

namespace Labyrinth {
namespace Hardware {

void beginBoard() {}
void beginClock() {}
void beginMatrix() {}
uint32_t millis() { Mock::pump(); return Mock::now; }
uint32_t micros() { return Mock::now * 1000; }
uint8_t readButtons() { return Mock::buttons; }
void debugMove(uint8_t, uint8_t) {}
void prepareTwi() { Mock::address = 0x12; }

void setIndicators(uint8_t difficultyMask, bool alert)
{
    Mock::difficulty = difficultyMask;
    Mock::alert = alert;
}

void showFrame(const uint8_t *rows)
{
    ++Mock::frameCalls;
    Mock::rows.assign(rows, rows + 8);
}

} // namespace Hardware
} // namespace Labyrinth
