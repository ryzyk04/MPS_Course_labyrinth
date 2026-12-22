#include "communication/Node.h"
#include "drivers/Board.h"
#include "Config.h"

namespace Labyrinth {
namespace {

// Семибитный адрес модуля лабиринта на общей шине I²C.
constexpr uint8_t I2C_ADDRESS = 0x12;

constexpr uint16_t SEED_COUNT = 10000;
constexpr uint8_t DIFFICULTY_COUNT = 3;

PuzzleBus::RoundConfig makeStandaloneRound()
{
    // При каждом включении получаем новое случайное число из аналогового шума.
    const uint32_t randomValue = Hardware::randomStartupValue();
    PuzzleBus::RoundConfig round;
    round.id = 1;
    round.seed = randomValue % SEED_COUNT;
    round.difficulty = (randomValue / SEED_COUNT) % DIFFICULTY_COUNT;
    return round;
}

} // namespace

bool Node::begin()
{
    if (Config::STANDALONE) {
        // Создаём локальную команду GENERATE с новыми параметрами задания.
        PuzzleBus::Frame command;
        command.operation = PuzzleBus::Operation::Generate;
        command.status.type = PuzzleBus::PuzzleType::Labyrinth;
        command.status.round = makeStandaloneRound();
        return node_.receive(command);
    }

    // Настраиваем выводы, затем библиотека включает аппаратный TWI ведомого.
    Hardware::prepareTwi();
    return bus_.begin(I2C_ADDRESS);
}

Action Node::update()
{
    // Обрабатываем завершённый пакет вне прерывания и забираем готовую команду.
    if (!Config::STANDALONE) {
        bus_.update();
    }
    PuzzleBus::Command command;
    if (!node_.takeCommand(command)) {
        return Action::None;
    }

    // Преобразуем команду общего протокола в действие приложения лабиринта.
    return command.operation == PuzzleBus::Operation::Generate
        ? Action::NewGame : Action::Halt;
}

void Node::ready()
{
    // Уровень подготовлен, можно сообщить ведущему о готовности.
    node_.ready();
}

void Node::smallError()
{
    // Увеличиваем счётчик малых ошибок при столкновении со стеной или границей.
    node_.smallError();
}

void Node::solved()
{
    // Фиксируем успешное завершение задания.
    node_.finish(true);
}

void Node::sync()
{
    // Обслуживаем обмен и заново формируем пакет статуса с результатом текущего хода.
    if (!Config::STANDALONE) {
        bus_.update();
    }
}

} // namespace Labyrinth
