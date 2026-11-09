#include "game/Keys.h"
#include "Config.h"

namespace Labyrinth {

void Keys::reset()
{
    last_ = Direction::None;
    pressedAt_ = repeatedAt_ = 0;
}

Direction Keys::update(uint8_t pressedMask, uint32_t now)
{
    Direction key = Direction::None;
    for (uint8_t i = 0; i < 4; ++i) {
        if (pressedMask & (1U << i)) {
            key = Direction(i);
            break;
        }
    }

    if (key != last_) {
        last_ = key;
        pressedAt_ = repeatedAt_ = now;
        return key;
    }

    // Строгое > сохраняет прежнюю границу начала и частоты повторов.
    if (key != Direction::None &&
        uint32_t(now - pressedAt_) > Config::REPEAT_DELAY_MS &&
        uint32_t(now - repeatedAt_) > Config::REPEAT_RATE_MS) {
        repeatedAt_ = now;
        return key;
    }
    return Direction::None;
}

} // namespace Labyrinth
