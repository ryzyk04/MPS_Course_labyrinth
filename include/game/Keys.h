#pragma once

#include "game/Game.h"

namespace Labyrinth {

// Подтверждает стабильные нажатия кнопок и выдаёт один ход на каждое нажатие.
// При одновременных новых нажатиях приоритет Up, Down, Left, Right.
class Keys {
public:
    void reset();
    Direction update(uint8_t pressedMask, uint32_t now);

private:
    static constexpr uint8_t BUTTON_COUNT = 4;

    // Сырые и подтверждённые состояния кнопок, время последнего изменения каждого входа.
    uint8_t rawMask_ = 0;
    uint8_t stableMask_ = 0;
    uint32_t changedAt_[BUTTON_COUNT] = {};
};

} // namespace Labyrinth
