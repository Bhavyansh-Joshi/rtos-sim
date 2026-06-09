#include "Scheduler.hpp"
#include "ResourceManager.hpp"
#include "SimClock.hpp"
#include <iostream>

void Scheduler::add_task(std::shared_ptr<Task> task) {
    all_tasks_.push_back(task);
    ready_queues_[static_cast<int>(task->priority)].push(task);
}

void Scheduler::add_task_at(uint64_t tick, std::shared_ptr<Task> task) {
    all_tasks_.push_back(task);
    deferred_.push_back({tick, task});
}

void Scheduler::set_resource_manager(ResourceManager* rm) {
    rm_ = rm;
}

void Scheduler::admit_deferred() {
    for (auto& d : deferred_) {
        if (d.arrival_tick == SimClock::now() &&
            d.task->state == TaskState::READY) {
            ready_queues_[static_cast<int>(d.task->priority)].push(d.task);
        }
    }
}

std::shared_ptr<Task> Scheduler::pick_next() {
    for (int p = 2; p >= 0; --p) {
        auto& q = ready_queues_[p];
        while (!q.empty()) {
            auto t = q.front(); q.pop();
            if (t->state == TaskState::READY) return t;
        }
    }
    return nullptr;
}

void Scheduler::preempt_if_needed() {
    if (!running_task_) return;
    for (int p = static_cast<int>(running_task_->priority) + 1; p <= 2; ++p) {
        if (!ready_queues_[p].empty()) {
            running_task_->state = TaskState::READY;
            ready_queues_[static_cast<int>(running_task_->priority)]
                .push(running_task_);
            running_task_ = nullptr;
            return;
        }
    }
}

void Scheduler::requeue_boosted(std::shared_ptr<Task> task) {
    // Task was sitting in a ready queue at old priority.
    // Mark it READY and re-insert at new priority.
    // pick_next() skips non-READY tasks so the stale entry is harmless.
    task->state = TaskState::READY;
    ready_queues_[static_cast<int>(task->priority)].push(task);
}

void Scheduler::tick() {
    admit_deferred();
    preempt_if_needed();

    if (!running_task_) {
        running_task_ = pick_next();
        if (running_task_) running_task_->state = TaskState::RUNNING;
    }

    if (!running_task_) {
        std::cout << "[Tick " << SimClock::now() << "] CPU idle\n";
        SimClock::advance();
        return;
    }

    auto& task   = running_task_;
    auto& action = task->script[task->script_index];

    std::cout << "[Tick " << SimClock::now() << "] "
              << task->name
              << " (prio=" << static_cast<int>(task->priority) << ")";

    switch (action.type) {
        case ActionType::EXECUTE:
            std::cout << " EXECUTE";
            ++task->script_index;
            break;

        case ActionType::ACQUIRE: {
            bool got_it = rm_->acquire(action.resource_id, task);
            if (got_it) {
                std::cout << " ACQUIRE(res=" << action.resource_id
                          << ") -> acquired";
                ++task->script_index;
            } else {
                std::cout << " ACQUIRE(res=" << action.resource_id
                          << ") -> BLOCKED\n";

                // After PIP boost the owner may have higher priority now.
                // Re-queue it so the scheduler sees its new priority level.
                auto& res = rm_->get(action.resource_id);
                if (res.owner &&
                    res.owner->priority != res.owner->base_priority) {
                    requeue_boosted(res.owner);
                }

                running_task_ = nullptr;
                SimClock::advance();
                return;
            }
            break;
        }

        case ActionType::RELEASE: {
            std::cout << " RELEASE(res=" << action.resource_id << ")";
            auto unblocked = rm_->release(action.resource_id, task);
            ++task->script_index;
            if (unblocked) {
                ready_queues_[static_cast<int>(unblocked->priority)]
                    .push(unblocked);
            }
            break;
        }
    }

    std::cout << " (remaining=" << task->burst_remaining() << ")\n";

    if (task->script_index >= task->script.size()) {
        task->state   = TaskState::FINISHED;
        running_task_ = nullptr;
    }

    SimClock::advance();
}

bool Scheduler::all_done() const {
    for (auto& t : all_tasks_)
        if (t->state != TaskState::FINISHED) return false;
    return true;
}
