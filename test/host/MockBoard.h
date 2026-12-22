#pragma once

#include "TestBus.h"
#include "HostBus.h"

#include <array>
#include <deque>
#include <stdexcept>
#include <vector>

namespace Mock {
inline uint32_t now = 0;
inline uint8_t buttons = 0, address = 0;
inline bool alert = false;
inline unsigned frameCalls = 0;
inline unsigned roundReports = 0;
inline uint16_t reportedSeed = 0;
inline uint8_t reportedDifficulty = 0;
inline uint32_t startupRandomValue = 12345;
inline std::array<uint8_t, PuzzleBus::FRAME_SIZE> reply = {};
inline std::deque<std::array<uint8_t, PuzzleBus::FRAME_SIZE>> commands;
inline std::vector<uint8_t> rows;

inline void reset()
{
    now = 0;
    buttons = address = 0;
    alert = false;
    frameCalls = 0;
    roundReports = 0;
    reportedSeed = 0;
    reportedDifficulty = 0;
    startupRandomValue = 12345;
    reply = {};
    commands.clear();
    rows.clear();
}

inline void pump()
{
    if (!commands.empty()) {
        HostBus::deliver(commands.front().data(), commands.front().size());
        commands.pop_front();
    }
}

inline TestBus::Frame status()
{
    const auto data = HostBus::reply();
    std::copy(data.begin(), data.end(), reply.begin());
    TestBus::Frame frame;
    if (!TestBus::decode(reply.data(), reply.size(), frame)) {
        throw std::runtime_error("invalid status");
    }
    return frame;
}

inline void deliver(uint64_t round, uint16_t seed = 0, uint8_t difficulty = 0,
                    uint8_t operation = TestBus::GENERATE, uint8_t type = TestBus::LABYRINTH)
{
    TestBus::Frame frame;
    frame.type = type;
    frame.operation = operation;
    frame.round = round;
    frame.seed = seed;
    frame.difficulty = difficulty;
    commands.emplace_back();
    TestBus::encode(frame, commands.back().data());
}
}
