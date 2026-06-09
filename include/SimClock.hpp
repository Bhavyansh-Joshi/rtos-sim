#pragma once
#include <cstdint>

class SimClock {
public:
    static uint64_t tick;
    static void advance() { ++tick; }
    static uint64_t now() { return tick; }
};
