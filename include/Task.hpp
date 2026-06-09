#pragma once
#include <cstdint>
#include <string>

enum class TaskState {
    READY,
    RUNNING,
    BLOCKED,
    SLEEPING,
    FINISHED
};

enum class Priority {
    LOW    = 0,
    MEDIUM = 1,
    HIGH   = 2
};

struct Task {
    uint32_t    id;
    std::string name;
    Priority    priority;
    TaskState   state;

    uint32_t    burst_total;     // total ticks needed to finish
    uint32_t    burst_remaining; // ticks left

    int32_t     resource_held;        // -1 if none
    int32_t     resource_waiting_for; // -1 if none

    Task(uint32_t id, std::string name, Priority prio, uint32_t burst)
        : id(id), name(std::move(name)), priority(prio),
          state(TaskState::READY), burst_total(burst),
          burst_remaining(burst), resource_held(-1),
          resource_waiting_for(-1) {}
};
