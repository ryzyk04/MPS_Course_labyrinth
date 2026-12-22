#include "game/Display.h"
#include "drivers/Board.h"
#include "Config.h"

#include <string.h>

namespace Labyrinth {
namespace {

// Каждый байт описывает одну строку матрицы, старший бит находится слева.
constexpr uint8_t MATRIX_SIZE = 8;
constexpr uint8_t LEFT_PIXEL = (1 << 7);
constexpr uint8_t ALL_PIXELS = 0xFF;

} // namespace

void renderFrame(const Game &game, uint32_t now, uint8_t rows[8])
{
    // Начинаем построение кадра с выключенной матрицы.
    memset(rows, 0, MATRIX_SIZE);

    // После победы чередуем полное включение и выключение до конца анимации.
    if (game.state() == State::Solved) {
        const uint32_t elapsed = now - game.solvedAt();
        const uint32_t duration = uint32_t(Config::WIN_FLASH_MS) * Config::WIN_FLASH_COUNT * 2;
        if (elapsed >= duration || (elapsed / Config::WIN_FLASH_MS) % 2 == 0) {
            memset(rows, ALL_PIXELS, MATRIX_SIZE);
        }
        return;
    }
    // В состоянии ожидания оставляем матрицу выключенной.
    if (game.state() != State::Playing) {
        return;
    }

    // У игрового поля ось Y растёт вверх, у матрицы номера строк растут вниз.
    // Финиш мигает, клетка игрока подсвечивается постоянно.
    if (Config::SHOW_FINISH && (now / Config::FINISH_BLINK_MS) % 2) {
        rows[MATRIX_SIZE - 1 - game.level().finishY] |= LEFT_PIXEL >> game.level().finishX;
    }
    rows[MATRIX_SIZE - 1 - game.y()] |= LEFT_PIXEL >> game.x();
}

void Display::update(const Game &game, uint32_t now)
{
    // Формируем новый кадр и передаём его драйверу только при изменении изображения.
    uint8_t rows[MATRIX_SIZE];
    renderFrame(game, now, rows);
    if (first_ || memcmp(rows_, rows, sizeof(rows))) {
        memcpy(rows_, rows, sizeof(rows));
        Hardware::showFrame(rows_);
        first_ = false;
    }

    // Индикатор ошибки обновляется независимо от изображения на матрице.
    Hardware::setAlert(game.alertActive(now));
}

} // namespace Labyrinth
