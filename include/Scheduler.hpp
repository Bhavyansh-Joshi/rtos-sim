#pragma once
#include "Task.hpp"
#include <vector>
#include <queue>
#include <memory>

class ResourceManager;

struct DeferredTask {
    uint64_t              arrival_tick;
    std::shared_ptr<Task> task;
};

class Scheduler {
public:
    void add_task(std::shared_ptr<Task> task);
    void add_task_at(uint64_t tick, std::shared_ptr<Task> task);
    void set_resource_manager(ResourceManager* rm);
    void tick();
    bool all_done() const;
    std::shared_ptr<Task> current_task() const { return running_task_; }

private:
    std::queue<std::shared_ptr<Task>>  ready_queues_[3];
    std::vector<std::shared_ptr<Task>> all_tasks_;
    std::vector<DeferredTask>          deferred_;
    std::shared_ptr<Task>              running_task_ = nullptr;
    ResourceManager*                   rm_           = nullptr;

    std::shared_ptr<Task> pick_next();
    void preempt_if_needed();
    void admit_deferred();
    void requeue_boosted(std::shared_ptr<Task> task);
};
