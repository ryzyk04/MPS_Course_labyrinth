#include "game/Game.h"
#include "Config.h"

namespace Labyrinth {

bool Game::start(uint16_t seed, Difficulty difficulty)
{
    // По параметрам задания находим уровень и загружаем его описание из Flash.
    const uint8_t index = levelIndex(seed, difficulty);
    Level level;
    if (!loadLevel(index, level)) {
        return false;
    }

    // Устанавливаем игрока в стартовую клетку и сбрасываем состояние предыдущей игры.
    level_ = level;
    index_ = index;
    x_ = level.startX;
    y_ = level.startY;
    state_ = State::Playing;
    alert_ = false;
    solvedAt_ = 0;
    return true;
}

void Game::stop()
{
    // Возвращаем модуль в ожидание и выключаем индикацию ошибки.
    state_ = State::Waiting;
    alert_ = false;
}

Event Game::move(Direction direction, uint32_t now)
{
    // Выполняем ход только в активной игре и при наличии допустимого направления.
    if (state_ != State::Playing || direction >= Direction::None) {
        return Event::None;
    }

    // Вычисляем координаты предполагаемого хода со знаковым типом для проверки границ.
    int8_t nextX = x_;
    int8_t nextY = y_;
    switch (direction) {
    case Direction::Up: ++nextY; break;
    case Direction::Down: --nextY; break;
    case Direction::Left: --nextX; break;
    case Direction::Right: ++nextX; break;
    case Direction::None: break;
    }

    // При столкновении оставляем игрока на месте и запускаем вспышку ошибки.
    const bool outside = nextX < 0 || nextY < 0 || nextX >= level_.size || nextY >= level_.size;
    if (outside || wallBetween(level_, x_, y_, nextX, nextY)) {
        alert_ = true;
        alertAt_ = now;
        return Event::SmallError;
    }

    // Разрешённый ход изменяет координаты. В клетке финиша фиксируем победу.
    x_ = nextX;
    y_ = nextY;
    if (Config::SHOW_FINISH && x_ == level_.finishX && y_ == level_.finishY) {
        state_ = State::Solved;
        solvedAt_ = now;
        return Event::Solved;
    }
    return Event::Moved;
}

bool Game::alertActive(uint32_t now) const
{
    // Индикатор горит в течение ALERT_MS после последнего столкновения.
    return alert_ && uint32_t(now - alertAt_) < Config::ALERT_MS;
}

} // namespace Labyrinth
