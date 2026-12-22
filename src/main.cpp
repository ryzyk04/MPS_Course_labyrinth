#include "Application.h"
#include "drivers/Board.h"

#include <avr/interrupt.h>

namespace {
// Единственный объект приложения хранит состояние модуля между итерациями цикла.
Labyrinth::Application application;
}

int main()
{
    // Настраиваем выводы платы, таймер и светодиодную матрицу.
    Labyrinth::Hardware::beginBoard();
    Labyrinth::Hardware::beginClock();
    Labyrinth::Hardware::beginMatrix();
    // Запускаем приложение и разрешаем аппаратные прерывания.
    application.begin();
    sei();

    // Основной цикл непрерывно обслуживает игру, индикацию и обмен по I²C.
    for (;;) {
        application.update();
    }
}
