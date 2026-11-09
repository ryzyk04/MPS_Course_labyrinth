#include "Application.h"
#include "drivers/Board.h"

namespace Labyrinth {

void Application::begin()
{
    node_.begin();
    keys_.reset();
}

void Application::update()
{
    const uint32_t now = Hardware::millis();
    const Action action = node_.update();
    if (action == Action::NewGame) {
        game_.start(node_.status().round.seed, Difficulty(node_.status().round.difficulty));
        node_.ready();
        keys_.reset();
    } else if (action == Action::Halt) {
        game_.stop();
        keys_.reset();
    }

    if (game_.state() == State::Playing) {
        const Direction key = keys_.update(Hardware::readButtons(), now);
        const Event event = game_.move(key, now);
        if (event == Event::SmallError) {
            node_.smallError();
        } else if (event == Event::Solved) {
            node_.solved();
        }
        if (key != Direction::None) {
            Hardware::debugMove(game_.x(), game_.y());
        }
    }
    display_.update(game_, now);
    node_.sync();
}

} // namespace Labyrinth
