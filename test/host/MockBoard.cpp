#include "MockBoard.h"
#include "drivers/Board.h"

#include <algorithm>

namespace Labyrinth {
namespace Hardware {

void beginBoard() {}
void beginClock() {}
void beginMatrix() {}
uint32_t millis() { Mock::pump(); return Mock::now; }
uint8_t readButtons() { return Mock::buttons; }
uint32_t randomStartupValue() { return Mock::startupRandomValue; }
void debugRound(uint16_t seed, uint8_t difficulty)
{
    ++Mock::roundReports;
    Mock::reportedSeed = seed;
    Mock::reportedDifficulty = difficulty;
}
void debugMove(uint8_t, uint8_t) {}
void prepareTwi() { Mock::address = 0x12; }

void setAlert(bool alert)
{
    Mock::alert = alert;
}

void showFrame(const uint8_t *rows)
{
    ++Mock::frameCalls;
    Mock::rows.assign(rows, rows + 8);
}

} // namespace Hardware
} // namespace Labyrinth
