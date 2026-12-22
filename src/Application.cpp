#include "Application.h"
#include "drivers/Board.h"
#include "Config.h"

namespace Labyrinth {

void Application::begin()
{
    // Запускаем I²C или создаём локальное задание, сбрасываем состояние кнопок.
    node_.begin();
    keys_.reset();
}

void Application::update()
{
    // Одно значение времени используется для всех действий текущей итерации.
    const uint32_t now = Hardware::millis();
    // Опрашиваем кнопки и вне игры, чтобы удержание при смене задания не создавало ход.
    const Direction key = keys_.update(Hardware::readButtons(), now);

    // Обрабатываем команды запуска и остановки задания.
    const Action action = node_.update();
    if (action == Action::NewGame) {
        const auto &round = node_.status().round;
        game_.start(round.seed, Difficulty(round.difficulty));
        node_.ready();
        // При запуске автономной игры сообщаем параметры задания в Serial Monitor.
        if (Config::STANDALONE) {
            Hardware::debugRound(round.seed, round.difficulty);
        }
    } else if (action == Action::Halt) {
        game_.stop();
    }

    // Только подтверждённое новое нажатие во время игры вызывает ход.
    if (game_.state() == State::Playing) {
        const Event event = game_.move(key, now);

        // Сообщаем ведущему об ошибке или успешном прохождении лабиринта.
        if (event == Event::SmallError) {
            node_.smallError();
        } else if (event == Event::Solved) {
            node_.solved();
        }
        // При попытке хода отправляем текущие координаты в отладочный UART.
        if (key != Direction::None) {
            Hardware::debugMove(game_.x(), game_.y());
        }
    }
    // Обновляем индикацию и подготавливаем актуальный статус для ответа по I²C.
    display_.update(game_, now);
    node_.sync();
}

} // namespace Labyrinth
