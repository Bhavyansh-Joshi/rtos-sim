#pragma once
#include <cstdint>
#include <string>
#include <vector>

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

enum class ActionType {
    EXECUTE,
    ACQUIRE,
    RELEASE
};

struct Action {
    ActionType type;
    int        resource_id;
};

struct Task {
    uint32_t             id;
    std::string          name;
    Priority             priority;
    Priority             base_priority;  // original priority before any boost
    TaskState            state;

    std::vector<Action>  script;
    uint32_t             script_index;

    int32_t              resource_held;
    int32_t              resource_waiting_for;

    Task(uint32_t id, std::string name, Priority prio, std::vector<Action> script)
        : id(id), name(std::move(name)), priority(prio),
          base_priority(prio), state(TaskState::READY),
          script(std::move(script)), script_index(0),
          resource_held(-1), resource_waiting_for(-1) {}

    void reset() {
        state          = TaskState::READY;
        script_index   = 0;
        priority       = base_priority;
        resource_held  = -1;
        resource_waiting_for = -1;
    }

    uint32_t burst_remaining() const {
        return static_cast<uint32_t>(script.size()) - script_index;
    }
};
