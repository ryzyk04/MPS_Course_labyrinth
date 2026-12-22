#include "Application.h"
#include "Config.h"
#include "MockBoard.h"
#include "Test.h"

#include <avr/io.h>
#include <vector>

using namespace Labyrinth;

namespace {

void localRound()
{
    Mock::reset();
    TWCR = 0;
    Node node;
    CHECK(node.begin());
    CHECK(node.status().state == PuzzleBus::State::Preparing);
    CHECK(PuzzleBus::validRound(node.status().round));
    CHECK(node.update() == Action::NewGame);
    CHECK(node.update() == Action::None);
    node.ready();
    CHECK(node.status().state == PuzzleBus::State::Playing);
    node.smallError();
    CHECK(node.status().smallErrors == 1);
    node.solved();
    CHECK(node.status().state == PuzzleBus::State::Solved);
    node.sync();
    CHECK(Mock::address == 0 && TWCR == 0);
}

void newRoundsAfterReset()
{
    uint32_t visitedLevels = 0;

    // На каждом запуске АЦП выдаёт новое случайное число.
    for (unsigned startup = 0; startup < 27; ++startup) {
        Mock::startupRandomValue = uint32_t(startup / 9) * 10000 + startup % 9;
        Node node;
        CHECK(node.begin());
        const auto round = node.status().round;
        CHECK(PuzzleBus::validRound(round));
        CHECK(round.seed == startup % 9);
        CHECK(round.difficulty == startup / 9);

        const uint8_t index = levelIndex(round.seed, Difficulty(round.difficulty));
        CHECK(index < LEVEL_COUNT);
        visitedLevels |= (1UL << index);
    }

    CHECK(visitedLevels == (1UL << LEVEL_COUNT) - 1);
}

void applicationStartsWithoutMaster()
{
    Mock::reset();
    TWCR = 0;
    Application app;
    app.begin();
    app.update();

    CHECK(Mock::roundReports == 1);
    CHECK(Mock::reportedSeed <= 9999);
    CHECK(Mock::reportedDifficulty <= 2);

    Game expected;
    CHECK(expected.start(Mock::reportedSeed, Difficulty(Mock::reportedDifficulty)));
    uint8_t rows[8];
    renderFrame(expected, Mock::now, rows);
    CHECK(Mock::rows == std::vector<uint8_t>(rows, rows + 8));

    // Проверяем, что ход выполняется после подтверждённого нажатия.
    Mock::buttons = (1 << uint8_t(Direction::Down));
    Mock::now = 1;
    app.update();
    CHECK(Mock::rows == std::vector<uint8_t>(rows, rows + 8));
    Mock::now += Config::BUTTON_DEBOUNCE_MS;
    app.update();
    expected.move(Direction::Down, Mock::now);
    renderFrame(expected, Mock::now, rows);
    CHECK(Mock::rows == std::vector<uint8_t>(rows, rows + 8));
    CHECK(Mock::alert == expected.alertActive(Mock::now));

    // Удержание не создаёт дополнительных ходов даже в течение нескольких секунд.
    Mock::now += 5000;
    app.update();
    renderFrame(expected, Mock::now, rows);
    CHECK(Mock::rows == std::vector<uint8_t>(rows, rows + 8));
    CHECK(Mock::alert == expected.alertActive(Mock::now));
    CHECK(Mock::roundReports == 1);
    CHECK(Mock::address == 0 && TWCR == 0);
}

} // namespace

int main()
{
    try {
        run("local round parameters and game status with TWI disabled", localRound);
        run("random startup parameters select all 27 levels", newRoundsAfterReset);
        run("automatic game start and button input without a master", applicationStartsWithoutMaster);
        std::cout << cases << " groups, " << checks << " checks\n";
    } catch (const std::exception &error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
