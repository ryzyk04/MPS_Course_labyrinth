#include "game/Keys.h"
#include "Config.h"

namespace Labyrinth {

void Keys::reset()
{
    // Начинаем с отпущенных кнопок и сбрасываем таймеры антидребезга.
    rawMask_ = stableMask_ = 0;
    for (uint32_t &time : changedAt_) {
        time = 0;
    }
}

Direction Keys::update(uint8_t pressedMask, uint32_t now)
{
    // Выделяем биты кнопок, которые изменили состояние с прошлого опроса.
    const uint8_t changed = pressedMask ^ rawMask_;
    rawMask_ = pressedMask;

    Direction direction = Direction::None;
    for (uint8_t i = 0; i < BUTTON_COUNT; ++i) {
        const uint8_t button = (1 << i);

        // При каждом изменении входа заново начинаем отсчёт антидребезга.
        if (changed & button) {
            changedAt_[i] = now;
            continue;
        }

        // Подтверждаем новое состояние только после устойчивого сигнала.
        if (((rawMask_ ^ stableMask_) & button) &&
            uint32_t(now - changedAt_[i]) >= Config::BUTTON_DEBOUNCE_MS) {
            stableMask_ ^= button;

            // Ход выполняем при подтверждённом нажатии. Отпускание разрешает следующее.
            if ((stableMask_ & button) && direction == Direction::None) {
                direction = Direction(i);
            }
        }
    }
    return direction;
}

} // namespace Labyrinth
