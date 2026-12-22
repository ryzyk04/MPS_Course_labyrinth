#pragma once

#include "game/Game.h"

namespace Labyrinth {

// Формат строк MAX7219: строка 0 сверху, старший бит слева.
void renderFrame(const Game &game, uint32_t now, uint8_t rows[8]);

// Обновляет матрицу и светодиод ошибки с учётом состояния игры и времени.
class Display {
public:
    void update(const Game &game, uint32_t now);

private:
    // Последний отправленный кадр для исключения повторной передачи того же изображения.
    uint8_t rows_[8] = {};
    bool first_ = true;
};

} // namespace Labyrinth
