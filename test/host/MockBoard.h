#pragma once

#include "module_bus.h"

#include <array>
#include <deque>
#include <stdexcept>
#include <vector>

namespace Mock {
inline uint32_t now = 0;
inline uint8_t buttons = 0, address = 0, difficulty = 0;
inline bool alert = false;
inline unsigned frameCalls = 0;
inline std::array<uint8_t, 20> reply = {};
inline std::deque<std::array<uint8_t, 20>> commands;
inline std::vector<uint8_t> rows;

inline void reset()
{
    now = 0;
    buttons = address = difficulty = 0;
    alert = false;
    frameCalls = 0;
    reply = {};
    commands.clear();
    rows.clear();
}

inline ModuleBus::Frame status()
{
    ModuleBus::Frame frame;
    if (!ModuleBus::decode(reply.data(), reply.size(), frame)) {
        throw std::runtime_error("invalid status");
    }
    return frame;
}

inline void deliver(uint64_t round, uint16_t seed = 0, uint8_t difficulty = 0,
                    uint8_t operation = ModuleBus::GENERATE, uint8_t type = ModuleBus::LABYRINTH)
{
    ModuleBus::Frame frame;
    frame.type = type;
    frame.operation = operation;
    frame.round = round;
    frame.seed = seed;
    frame.difficulty = difficulty;
    commands.emplace_back();
    ModuleBus::encode(frame, commands.back().data());
}
}
