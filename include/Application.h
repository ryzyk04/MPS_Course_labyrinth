#pragma once

#include "game/Game.h"
#include "game/Keys.h"
#include "game/Display.h"
#include "communication/Node.h"

namespace Labyrinth {

// Приложение связывает игру, кнопки, индикацию и обмен по I²C.
class Application {
public:
    void begin();
    void update();

private:
    Game game_;       // Состояние игрового поля и положение игрока.
    Keys keys_;       // Обработка отдельных нажатий с антидребезгом.
    Display display_; // Формирование и вывод изображения.
    Node node_;       // Команды и статус для ведущего устройства.
};

} // namespace Labyrinth
