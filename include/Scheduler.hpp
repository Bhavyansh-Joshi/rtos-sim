#pragma once
#include "Task.hpp"
#include <vector>
#include <queue>
#include <memory>
#include <functional>

class Scheduler {
public:
    void add_task(std::shared_ptr<Task> task);
    void tick();
    bool all_done() const;
    std::shared_ptr<Task> current_task() const { return running_task_; }

private:
    // One ready queue per priority level
    std::queue<std::shared_ptr<Task>> ready_queues_[3];
    std::vector<std::shared_ptr<Task>> all_tasks_;
    std::shared_ptr<Task> running_task_ = nullptr;

    std::shared_ptr<Task> pick_next();
    void preempt_if_needed();
};
