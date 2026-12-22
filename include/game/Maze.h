#pragma once

#include <stdint.h>

namespace Labyrinth {

enum Difficulty : uint8_t { EASY, MEDIUM, HARD };
constexpr uint8_t MAZES_PER_DIFFICULTY = 9;
constexpr uint8_t LEVEL_COUNT = 27;
constexpr uint8_t INVALID_LEVEL_INDEX = 0xFF; // Признак отсутствующего уровня.

// Две соседние клетки, между которыми находится стена.
struct Wall {
    uint8_t x1, y1, x2, y2;
};

// Описание уровня: размер квадратного поля, старт, финиш и массив стен.
struct Level {
    uint8_t size;
    uint8_t difficulty;
    uint8_t startX, startY;
    uint8_t finishX, finishY;
    const Wall *walls; // Адрес стен во flash, читать только через readWall().
    uint8_t wallCount;
};

// Хранилище копирует из flash только описание уровня или одну стену.
// При неверном индексе выходной объект не меняется.
bool loadLevel(uint8_t index, Level &out);
bool readWall(const Level &level, uint8_t index, Wall &out);

// Выбор уровня по параметрам задания и проверка перехода между клетками.
uint8_t levelIndex(uint16_t seed, Difficulty difficulty);
bool wallBetween(const Level &level, uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);

} // namespace Labyrinth
