#pragma once

#include "game/Game.h"

namespace Labyrinth {

// Сохраняет немедленный первый ход и автоповтор исходной прошивки.
// При нескольких кнопках приоритет Up, Down, Left, Right. Антидребезг не добавлен.
class Keys {
public:
    void reset();
    Direction update(uint8_t pressedMask, uint32_t now);

private:
    Direction last_ = Direction::None;
    uint32_t pressedAt_ = 0;
    uint32_t repeatedAt_ = 0;
};

} // namespace Labyrinth
