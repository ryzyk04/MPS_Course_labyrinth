#include "game/Display.h"
#include "drivers/Board.h"
#include "Config.h"

#include <string.h>

namespace Labyrinth {

void renderFrame(const Game &game, uint32_t now, uint8_t rows[8])
{
    memset(rows, 0, 8);
    if (game.state() == State::Solved) {
        const uint32_t elapsed = now - game.solvedAt();
        const uint32_t duration = uint32_t(Config::WIN_FLASH_MS) * Config::WIN_FLASH_COUNT * 2;
        if (elapsed >= duration || (elapsed / Config::WIN_FLASH_MS) % 2 == 0) {
            memset(rows, 0xFF, 8);
        }
        return;
    }
    if (game.state() != State::Playing) {
        return;
    }

    if (Config::SHOW_FINISH && (now / Config::FINISH_BLINK_MS) % 2) {
        rows[7 - game.level().finishY] |= 0x80 >> game.level().finishX;
    }
    rows[7 - game.y()] |= 0x80 >> game.x();
}

void Display::update(const Game &game, uint32_t now)
{
    uint8_t rows[8];
    renderFrame(game, now, rows);
    if (first_ || memcmp(rows_, rows, sizeof(rows))) {
        memcpy(rows_, rows, sizeof(rows));
        Hardware::showFrame(rows_);
        first_ = false;
    }

    const uint8_t difficultyMask = game.state() == State::Waiting
        ? 0 : uint8_t(1U << game.level().difficulty);
    Hardware::setIndicators(difficultyMask, game.alertActive(now));
}

} // namespace Labyrinth
