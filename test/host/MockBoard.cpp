#include "MockBoard.h"
#include "drivers/Board.h"

#include <algorithm>

namespace Labyrinth {
namespace Hardware {

void beginBoard() {}
void beginClock() {}
void beginMatrix() {}
uint32_t millis() { return Mock::now; }
uint32_t micros() { return Mock::now * 1000; }
uint8_t readButtons() { return Mock::buttons; }
void debugMove(uint8_t, uint8_t) {}
void beginTwi(uint8_t address) { Mock::address = address; }

void publishStatus(const uint8_t *packet)
{
    std::copy(packet, packet + ModuleBus::FRAME_SIZE, Mock::reply.begin());
}

bool takeCommand(uint8_t *packet)
{
    if (Mock::commands.empty()) {
        return false;
    }
    std::copy(Mock::commands.front().begin(), Mock::commands.front().end(), packet);
    Mock::commands.pop_front();
    return true;
}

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
