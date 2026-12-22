#include "game/Maze.h"

namespace Labyrinth {

uint8_t levelIndex(uint16_t seed, Difficulty difficulty)
{
    // Проверяем параметры задания. Каждой сложности соответствует группа из 9 уровней.
    if (seed > 9999 || difficulty > HARD) {
        return INVALID_LEVEL_INDEX;
    }
    // Остаток от деления seed выбирает один из девяти лабиринтов группы.
    return uint8_t(difficulty) * MAZES_PER_DIFFICULTY + seed % MAZES_PER_DIFFICULTY;
}

bool wallBetween(const Level &level, uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2)
{
    // Поочерёдно читаем стены из Flash и проверяем переход между двумя клетками.
    for (uint8_t i = 0; i < level.wallCount; ++i) {
        Wall wall;
        if (!readWall(level, i, wall)) {
            return true; // Некорректное описание не разрешает проход.
        }
        // Стена запрещает переход в обоих направлениях.
        const bool forward = wall.x1 == x1 && wall.y1 == y1 && wall.x2 == x2 && wall.y2 == y2;
        const bool backward = wall.x1 == x2 && wall.y1 == y2 && wall.x2 == x1 && wall.y2 == y1;
        if (forward || backward) {
            return true;
        }
    }
    return false;
}

} // namespace Labyrinth
