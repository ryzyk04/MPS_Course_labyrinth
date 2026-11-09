#include "Application.h"
#include "drivers/Board.h"

#include <avr/interrupt.h>

namespace {
Labyrinth::Application application;
}

int main()
{
    Labyrinth::Hardware::beginBoard();
    Labyrinth::Hardware::beginClock();
    Labyrinth::Hardware::beginMatrix();
    application.begin();
    sei();

    for (;;) {
        application.update();
    }
}
