#pragma once

#include <PuzzleBus/AvrTwi.h>

namespace Labyrinth {

// Действия приложения, полученные из команд ведущего устройства.
enum class Action : uint8_t { None, NewGame, Halt };

// Связывает игровое состояние с общей библиотекой протокола PuzzleBus.
// Библиотека обслуживает регистры TWI, прерывание TWI_vect и кодирование пакетов.
class Node {
public:
    Node() : node_(PuzzleBus::PuzzleType::Labyrinth), bus_(node_) {}

    bool begin();
    Action update();
    void ready();
    void smallError();
    void solved();
    void sync();

    const PuzzleBus::Status &status() const { return node_.status(); }

private:
    PuzzleBus::PuzzleNode node_; // Состояние задания и обработка команд протокола.
    PuzzleBus::AvrTwiNode bus_;   // Аппаратный обмен I²C в режиме ведомого.
};

} // namespace Labyrinth
