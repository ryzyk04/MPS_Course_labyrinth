#pragma once

#include "game/Game.h"
#include "game/Keys.h"
#include "game/Display.h"
#include "communication/Node.h"

namespace Labyrinth {

class Application {
public:
    void begin();
    void update();

private:
    Game game_;
    Keys keys_;
    Display display_;
    Node node_;
};

} // namespace Labyrinth
