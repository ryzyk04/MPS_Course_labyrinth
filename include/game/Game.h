#pragma once

#include "game/Maze.h"

namespace Labyrinth {

// Порядок направлений соответствует битам 0..3 маски нажатых кнопок.
enum class Direction : uint8_t { Up, Down, Left, Right, None };
// Состояния игры и возможные результаты одного хода.
enum class State : uint8_t { Waiting, Playing, Solved };
enum class Event : uint8_t { None, Moved, SmallError, Solved };

// Хранит текущее состояние игры и проверяет допустимость перемещений.
class Game {
public:
    bool start(uint16_t seed, Difficulty difficulty);
    void stop();
    Event move(Direction direction, uint32_t now);

    State state() const { return state_; }

    const Level &level() const { return level_; }

    uint8_t index() const { return index_; }

    uint8_t x() const { return x_; }

    uint8_t y() const { return y_; }

    uint32_t solvedAt() const { return solvedAt_; }

    bool alertActive(uint32_t now) const;

private:
    // Выбранный уровень и текущие координаты игрока.
    Level level_ = {};
    State state_ = State::Waiting;
    uint8_t index_ = INVALID_LEVEL_INDEX;
    uint8_t x_ = 0;
    uint8_t y_ = 0;

    // Состояние и время индикации столкновения, время начала анимации победы.
    bool alert_ = false;
    uint32_t alertAt_ = 0;
    uint32_t solvedAt_ = 0;
};

} // namespace Labyrinth
