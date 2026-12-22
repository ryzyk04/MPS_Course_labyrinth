#include "Test.h"
#include "OriginalMazes.h"
#include "MockBoard.h"
#include "Application.h"
#include "game/Display.h"
#include "game/Keys.h"
#include "Config.h"

#include <algorithm>
#include <cstring>
#include <queue>

using namespace Labyrinth;

namespace {

const int dx[] = {0, 0, -1, 1};
const int dy[] = {1, -1, 0, 0};

std::vector<Direction> route(uint8_t index, uint8_t targetX, uint8_t targetY, bool avoidFinish = false)
{
    const auto &maze = originalMazes[index];
    int previous[64];
    std::fill(previous, previous + 64, -1);
    std::queue<int> queue;
    const int start = maze.sy * 8 + maze.sx;
    const int target = targetY * 8 + targetX;
    queue.push(start);
    previous[start] = start;

    while (!queue.empty()) {
        const int cell = queue.front();
        queue.pop();
        if (cell == target) { break; }
        for (uint8_t direction = 0; direction < 4; ++direction) {
            if (maze.blocked[cell] & (1U << direction)) { continue; }
            const int nx = cell % 8 + dx[direction];
            const int ny = cell / 8 + dy[direction];
            const int next = ny * 8 + nx;
            if (avoidFinish && nx == maze.fx && ny == maze.fy && next != target) { continue; }
            if (previous[next] != -1) { continue; }
            previous[next] = cell;
            queue.push(next);
        }
    }

    if (previous[target] == -1) { return {}; }
    std::vector<Direction> path;
    for (int cell = target; cell != start; cell = previous[cell]) {
        const int before = previous[cell];
        for (uint8_t direction = 0; direction < 4; ++direction) {
            if (before % 8 + dx[direction] == cell % 8 &&
                before / 8 + dy[direction] == cell / 8) {
                path.push_back(Direction(direction));
                break;
            }
        }
    }
    std::reverse(path.begin(), path.end());
    return path;
}

void mazeData()
{
    for (uint8_t index = 0; index < LEVEL_COUNT; ++index) {
        const auto &old = originalMazes[index];
        Level level;
        CHECK(loadLevel(index, level));
        CHECK(level.size == old.size && level.difficulty == old.difficulty);
        CHECK(level.startX == old.sx && level.startY == old.sy);
        CHECK(level.finishX == old.fx && level.finishY == old.fy);
        CHECK(level.wallCount == old.count);

        uint64_t hash = 14695981039346656037ULL;
        auto add = [&](uint8_t byte) { hash = (hash ^ byte) * 1099511628211ULL; };
        for (uint8_t value : {level.size, level.difficulty, level.startX, level.startY,
                              level.finishX, level.finishY, level.wallCount}) {
            add(value);
        }
        for (uint8_t i = 0; i < level.wallCount; ++i) {
            Wall wall;
            CHECK(readWall(level, i, wall));
            add(wall.x1); add(wall.y1); add(wall.x2); add(wall.y2);
            CHECK(wall.x1 < level.size && wall.x2 < level.size);
            CHECK(wall.y1 < level.size && wall.y2 < level.size);
            CHECK(std::abs(int(wall.x1) - wall.x2) + std::abs(int(wall.y1) - wall.y2) == 1);
            CHECK(wallBetween(level, wall.x1, wall.y1, wall.x2, wall.y2));
            CHECK(wallBetween(level, wall.x2, wall.y2, wall.x1, wall.y1));
        }
        CHECK(hash == old.hash);

        for (uint8_t y = 0; y < level.size; ++y) {
            for (uint8_t x = 0; x < level.size; ++x) {
                for (uint8_t dir = 0; dir < 4; ++dir) {
                    const int nx = x + dx[dir], ny = y + dy[dir];
                    if (nx < 0 || ny < 0 || nx >= level.size || ny >= level.size) { continue; }
                    CHECK(wallBetween(level, x, y, nx, ny) ==
                          bool(old.blocked[y * 8 + x] & (1U << dir)));
                }
            }
        }
        const auto path = route(index, old.fx, old.fy);
        CHECK(!path.empty());
    }
}

void selection()
{
    for (uint8_t difficulty = 0; difficulty < 3; ++difficulty) {
        for (uint16_t seed = 0; seed <= 9999; ++seed) {
            const uint8_t expected = difficulty * 9 + seed % 9;
            CHECK(levelIndex(seed, Difficulty(difficulty)) == expected);
            Game game;
            CHECK(game.start(seed, Difficulty(difficulty)));
            CHECK(game.index() == expected);
            CHECK(game.x() == originalMazes[expected].sx && game.y() == originalMazes[expected].sy);
        }
    }

    Level level = {};
    level.size = 0xCC;
    CHECK(!loadLevel(27, level) && level.size == 0xCC);
    CHECK(!loadLevel(255, level) && level.size == 0xCC);
    Wall wall = {1, 2, 3, 4};
    CHECK(!readWall(level, 0, wall) && wall.x1 == 1);
    CHECK(loadLevel(0, level));
    CHECK(!readWall(level, level.wallCount, wall));
    CHECK(!readWall(level, 255, wall));
    CHECK(levelIndex(10000, EASY) == 0xFF);
    CHECK(levelIndex(0, Difficulty(3)) == 0xFF);
    CHECK(levelIndex(9999, Difficulty(255)) == 0xFF);
    Game game;
    CHECK(game.start(42, MEDIUM));
    const uint8_t index = game.index(), x = game.x(), y = game.y();
    CHECK(!game.start(10000, EASY));
    CHECK(!game.start(0, Difficulty(255)));
    CHECK(game.index() == index && game.x() == x && game.y() == y);
}

void movements()
{
    for (uint8_t index = 0; index < 27; ++index) {
        const auto &maze = originalMazes[index];
        for (uint8_t y = 0; y < maze.size; ++y) {
            for (uint8_t x = 0; x < maze.size; ++x) {
                if (x == maze.fx && y == maze.fy) { continue; }
                const auto path = route(index, x, y, true);
                if (path.empty() && (x != maze.sx || y != maze.sy)) { continue; }
                for (uint8_t dir = 0; dir < 4; ++dir) {
                    Game game;
                    CHECK(game.start(index % 9, Difficulty(index / 9)));
                    for (Direction step : path) {
                        CHECK(game.move(step, 10) == Event::Moved);
                    }
                    CHECK(game.x() == x && game.y() == y);
                    const bool blocked = maze.blocked[y * 8 + x] & (1U << dir);
                    const Event event = game.move(Direction(dir), 100);
                    if (blocked) {
                        CHECK(event == Event::SmallError && game.x() == x && game.y() == y);
                        CHECK(game.alertActive(199) && !game.alertActive(200));
                    } else {
                        CHECK(game.x() == x + dx[dir] && game.y() == y + dy[dir]);
                        CHECK(event == (game.x() == maze.fx && game.y() == maze.fy
                            ? Event::Solved : Event::Moved));
                    }
                }
            }
        }

        Game game;
        CHECK(game.start(index % 9, Difficulty(index / 9)));
        CHECK(game.move(Direction::None, 0) == Event::None);
        CHECK(game.move(Direction(255), 0) == Event::None);
        const auto path = route(index, maze.fx, maze.fy);
        for (size_t step = 0; step < path.size(); ++step) {
            CHECK(game.move(path[step], 777) == (step + 1 == path.size() ? Event::Solved : Event::Moved));
        }
        CHECK(game.state() == State::Solved && game.solvedAt() == 777);
        CHECK(game.move(Direction::Up, 778) == Event::None);
        CHECK(game.x() == maze.fx && game.y() == maze.fy);
        game.stop();
        CHECK(game.move(Direction::Down, 900) == Event::None);
        CHECK(game.state() == State::Waiting && !game.alertActive(900));
    }
}

void keys()
{
    Keys keys;
    const uint32_t debounce = Config::BUTTON_DEBOUNCE_MS;

    // Дребезг при нажатии и удержании даёт только один ход.
    keys.reset();
    CHECK(keys.update(0, 0) == Direction::None);
    CHECK(keys.update(1, 10) == Direction::None);
    CHECK(keys.update(0, 20) == Direction::None);
    CHECK(keys.update(1, 30) == Direction::None);
    CHECK(keys.update(1, 30 + debounce - 1) == Direction::None);
    CHECK(keys.update(1, 30 + debounce) == Direction::Up);
    CHECK(keys.update(1, 2000) == Direction::None);
    CHECK(keys.update(0, 2001) == Direction::None);
    CHECK(keys.update(0, 2001 + debounce - 1) == Direction::None);
    CHECK(keys.update(1, 2001 + debounce) == Direction::None);
    CHECK(keys.update(1, 2001 + 2 * debounce) == Direction::None);
    CHECK(keys.update(0, 3000) == Direction::None);
    CHECK(keys.update(0, 3000 + debounce) == Direction::None);
    CHECK(keys.update(1, 3001 + debounce) == Direction::None);
    CHECK(keys.update(1, 3001 + 2 * debounce) == Direction::Up);

    // Одновременное нажатие даёт один приоритетный ход, отпускание — ни одного.
    keys.reset();
    CHECK(keys.update(0xFF, 10) == Direction::None);
    CHECK(keys.update(0xFF, 10 + debounce) == Direction::Up);
    CHECK(keys.update(0xFE, 100) == Direction::None);
    CHECK(keys.update(0xFE, 100 + debounce) == Direction::None);
    CHECK(keys.update(0xFF, 101 + debounce) == Direction::None);
    CHECK(keys.update(0xFF, 101 + 2 * debounce) == Direction::Up);

    // Каждая кнопка фильтруется независимо от дребезга соседней.
    keys.reset();
    CHECK(keys.update(1, 10) == Direction::None);
    CHECK(keys.update(1, 10 + debounce) == Direction::Up);
    CHECK(keys.update(3, 100) == Direction::None);
    CHECK(keys.update(2, 110) == Direction::None);
    CHECK(keys.update(3, 120) == Direction::None);
    CHECK(keys.update(3, 100 + debounce) == Direction::Down);
    CHECK(keys.update(3, 1000) == Direction::None);

    // Переполнение millis не мешает подтверждению нажатия.
    keys.reset();
    const uint32_t start = UINT32_MAX - 10;
    CHECK(keys.update(1, start) == Direction::None);
    CHECK(keys.update(1, start + debounce - 1) == Direction::None);
    CHECK(keys.update(1, start + debounce) == Direction::Up);
    CHECK(keys.update(1, start + debounce + 1000) == Direction::None);
}

void displayAndWrap()
{
    Mock::reset();
    Game game;
    Display display;
    uint8_t rows[8];
    display.update(game, 0);
    CHECK(Mock::frameCalls == 1 && !Mock::alert);
    display.update(game, 1);
    CHECK(Mock::frameCalls == 1);

    for (uint8_t index = 0; index < 27; ++index) {
        const auto &maze = originalMazes[index];
        CHECK(game.start(index % 9, Difficulty(index / 9)));
        renderFrame(game, 299, rows);
        for (uint8_t row = 0; row < 8; ++row) {
            CHECK(rows[row] == (row == 7 - maze.sy ? 0x80 >> maze.sx : 0));
        }
        renderFrame(game, 300, rows);
        CHECK(rows[7 - maze.fy] & (0x80 >> maze.fx));
        renderFrame(game, 600, rows);
        CHECK(!(rows[7 - maze.fy] & (0x80 >> maze.fx)));
        display.update(game, 300);
    }

    const uint32_t start = UINT32_MAX - 50;
    CHECK(game.start(0, EASY));
    const auto &maze = originalMazes[0];
    const auto path = route(0, maze.fx, maze.fy);
    for (Direction step : path) { game.move(step, start); }
    CHECK(game.state() == State::Solved);
    for (uint32_t elapsed = 0; elapsed <= 2000; ++elapsed) {
        renderFrame(game, start + elapsed, rows);
        const uint8_t expected = elapsed >= 1600 || (elapsed / 200) % 2 == 0 ? 0xFF : 0;
        CHECK(std::all_of(rows, rows + 8, [&](uint8_t value) { return value == expected; }));
    }

    // Ошибка около переполнения, повторная ошибка продлевает вспышку.
    CHECK(game.start(5, EASY)); // Старт (0,0).
    CHECK(game.move(Direction::Down, start) == Event::SmallError);
    CHECK(game.alertActive(start + 99) && !game.alertActive(start + 100));
    CHECK(game.move(Direction::Left, start + 90) == Event::SmallError);
    CHECK(game.alertActive(start + 189) && !game.alertActive(start + 190));
    game.stop();
    display.update(game, start + 191);
    CHECK(!Mock::alert);
    CHECK(std::all_of(Mock::rows.begin(), Mock::rows.end(), [](uint8_t value) { return value == 0; }));
}

void protocolAndNode()
{
    Mock::reset();
    Node node;
    node.begin();
    auto advance = [&]() {
        Mock::pump();
        const Action action = node.update();
        if (action == Action::NewGame) { node.ready(); }
        node.sync();
        return action;
    };
    CHECK(Mock::address == 0x12 && Mock::status().state == TestBus::WAITING);
    node.smallError(); node.sync(); node.solved(); node.sync();
    CHECK(Mock::status().state == TestBus::WAITING);
    Mock::deliver(UINT64_MAX, 9999, 2);
    CHECK(advance() == Action::NewGame);
    CHECK(Mock::status().round == UINT64_MAX && Mock::status().seed == 9999);
    node.smallError(); node.sync();
    Mock::deliver(UINT64_MAX, 0, 0);
    CHECK(advance() == Action::None);
    CHECK(Mock::status().errors == 1 && Mock::status().seed == 9999);
    Mock::deliver(1, 0, 0, TestBus::GENERATE, TestBus::SIMON);
    CHECK(advance() == Action::None);

    for (uint16_t bit = 0; bit < TestBus::FRAME_SIZE * 8; ++bit) {
        Mock::deliver(1);
        Mock::commands.back()[bit / 8] ^= 1U << (bit % 8);
        CHECK(advance() == Action::None);
    }
    Mock::deliver(1, 10000);
    CHECK(advance() == Action::None);
    Mock::deliver(1, 0, 3);
    CHECK(advance() == Action::None);
    Mock::deliver(0);
    CHECK(advance() == Action::None);
    Mock::deliver(1, 0, 0, TestBus::STOP);
    CHECK(advance() == Action::None);
    Mock::deliver(UINT64_MAX, 0, 0, TestBus::STOP);
    CHECK(advance() == Action::Halt);
    node.solved(); node.sync(); node.smallError(); node.sync();
    CHECK(Mock::status().state == TestBus::STOPPED && Mock::status().errors == 1);
    Mock::deliver(UINT64_MAX);
    CHECK(advance() == Action::None);

    Mock::deliver(1);
    CHECK(advance() == Action::None);
    Mock::deliver(0, 0, 0, TestBus::RESET);
    CHECK(advance() == Action::Halt);
    Mock::deliver(1);
    CHECK(advance() == Action::NewGame);
    for (uint32_t i = 0; i < 65537; ++i) { node.smallError(); node.sync(); }
    CHECK(Mock::status().errors == UINT16_MAX);
    node.solved(); node.sync(); node.smallError(); node.sync();
    CHECK(Mock::status().state == TestBus::SOLVED && Mock::status().errors == UINT16_MAX);
    Mock::deliver(0, 0, 0, TestBus::RESET);
    CHECK(advance() == Action::Halt);
    CHECK(Mock::status().round == 0 && Mock::status().errors == 0);
    CHECK(advance() == Action::None);

    TestBus::Frame frame;
    CHECK(!TestBus::decode(nullptr, TestBus::FRAME_SIZE, frame));
    for (size_t size = 0; size < 40; ++size) {
        if (size == TestBus::FRAME_SIZE) { continue; }
        CHECK(!TestBus::decode(Mock::reply.data(), size, frame));
    }
}

// Одно физическое нажатие: устойчивое отпускание, затем устойчивое нажатие.
void press(Application &app, Direction direction)
{
    Mock::buttons = 0;
    app.update();
    Mock::now += Config::BUTTON_DEBOUNCE_MS;
    app.update();
    Mock::buttons = 1U << uint8_t(direction);
    app.update();
    Mock::now += Config::BUTTON_DEBOUNCE_MS;
    app.update();
}

void integration()
{
    for (uint8_t index = 0; index < 27; ++index) {
        Mock::reset();
        Application app;
        app.begin();
        app.update();
        CHECK(Mock::status().state == TestBus::WAITING);
        Mock::deliver(index + 1, index % 9, index / 9);
        app.update();
        CHECK(Mock::status().state == TestBus::PLAYING);
        const auto &maze = originalMazes[index];
        const auto path = route(index, maze.fx, maze.fy);
        for (Direction direction : path) {
            press(app, direction);
        }
        CHECK(Mock::status().state == TestBus::SOLVED && Mock::status().errors == 0);
        Mock::now += 2000;
        app.update();
        CHECK(std::all_of(Mock::rows.begin(), Mock::rows.end(), [](uint8_t b) { return b == 255; }));
        Mock::deliver(index + 1, 9999, 0);
        app.update();
        CHECK(Mock::status().state == TestBus::SOLVED);
        Mock::deliver(index + 1, 0, 0, TestBus::STOP);
        app.update();
        CHECK(Mock::status().state == TestBus::SOLVED);
        Mock::deliver(0, 0, 0, TestBus::RESET);
        app.update();
        CHECK(Mock::status().state == TestBus::WAITING && Mock::status().round == 0);
    }

    Mock::reset();
    Application app;
    app.begin();
    Mock::buttons = 2; // Удерживаем вниз до подтверждения первого нажатия.
    Mock::deliver(1, 5, 0); // Старт (0,0).
    app.update();
    CHECK(Mock::status().errors == 0 && !Mock::alert);
    Mock::now += Config::BUTTON_DEBOUNCE_MS;
    app.update();
    CHECK(Mock::status().errors == 1 && Mock::alert);
    Mock::now += Config::ALERT_MS;
    app.update();
    CHECK(!Mock::alert && Mock::status().errors == 1);
    Mock::now += 5000;
    app.update();
    CHECK(Mock::status().errors == 1);

    // Короткое отпускание при дребезге удерживаемой кнопки не создаёт новый ход.
    Mock::buttons = 0;
    app.update();
    Mock::now += Config::BUTTON_DEBOUNCE_MS - 1;
    Mock::buttons = 2;
    app.update();
    Mock::now += Config::BUTTON_DEBOUNCE_MS;
    app.update();
    CHECK(Mock::status().errors == 1);

    press(app, Direction::Down);
    CHECK(Mock::status().errors == 2 && Mock::alert);
    Mock::deliver(2, 5, 0);
    app.update();
    CHECK(Mock::status().round == 2 && Mock::status().errors == 0);
    Mock::now += 1000;
    app.update();
    CHECK(Mock::status().errors == 0 && !Mock::alert);
    press(app, Direction::Down);
    CHECK(Mock::status().round == 2 && Mock::status().errors == 1);
}

void interruptAnimation()
{
    for (uint32_t elapsed : {0, 199, 200, 399, 1599}) {
        for (uint8_t operation : {TestBus::STOP, TestBus::RESET, TestBus::GENERATE}) {
            Mock::reset();
            Application app;
            app.begin();
            Mock::deliver(1, 0, 0);
            app.update();
            const auto &maze = originalMazes[0];
            for (Direction direction : route(0, maze.fx, maze.fy)) {
                press(app, direction);
            }
            CHECK(Mock::status().state == TestBus::SOLVED);
            Mock::buttons = 0;
            Mock::now += elapsed;
            Mock::deliver(operation == TestBus::GENERATE ? 2 : 1, 5, 0, operation);
            app.update();
            if (operation == TestBus::STOP) {
                CHECK(Mock::status().state == TestBus::SOLVED);
            } else if (operation == TestBus::GENERATE) {
                CHECK(Mock::status().state == TestBus::PLAYING && Mock::status().round == 2);
                CHECK(Mock::rows[7] == 0x80); // Старт (0,0) новой схемы.
            } else {
                CHECK(Mock::status().state ==
                    (operation == TestBus::RESET ? TestBus::WAITING : TestBus::STOPPED));
                CHECK(!Mock::alert);
                CHECK(std::all_of(Mock::rows.begin(), Mock::rows.end(),
                                 [](uint8_t value) { return value == 0; }));
            }
        }
    }
}

} // namespace

int main()
{
    try {
        run("all 27 maps match original walls and every adjacent edge", mazeData);
        run("all 30000 seed/difficulty combinations and invalid inputs", selection);
        run("reachable cells, four directions, boundaries and BFS solutions", movements);
        run("button debounce, one move per press, priority and timer wrap", keys);
        run("matrix orientation, finish/win animation and alert wrap", displayAndWrap);
        run("CRC corruption, duplicate rounds, saturation, stop/reset", protocolAndNode);
        run("application solves all maps through gateway commands and buttons", integration);
        run("STOP, RESET and new round interrupt each win animation phase", interruptAnimation);
        std::cout << cases << " groups, " << checks << " checks\n";
    } catch (const std::exception &error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
