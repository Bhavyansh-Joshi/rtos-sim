#include "Scheduler.hpp"
#include "SimClock.hpp"
#include <iostream>

void Scheduler::add_task(std::shared_ptr<Task> task) {
    all_tasks_.push_back(task);
    ready_queues_[static_cast<int>(task->priority)].push(task);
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

void Scheduler::tick() {
    preempt_if_needed();

    if (!running_task_) {
        running_task_ = pick_next();
        if (running_task_) running_task_->state = TaskState::RUNNING;
    }

    if (running_task_) {
        std::cout << "[Tick " << SimClock::now() << "] "
                  << "Running: " << running_task_->name
                  << " (prio=" << static_cast<int>(running_task_->priority)
                  << ", remaining=" << running_task_->burst_remaining << ")\n";

        --running_task_->burst_remaining;
        if (running_task_->burst_remaining == 0) {
            running_task_->state = TaskState::FINISHED;
            running_task_ = nullptr;
        }
    } else {
        std::cout << "[Tick " << SimClock::now() << "] CPU idle\n";
    }

    SimClock::advance();
}

bool Scheduler::all_done() const {
    for (auto& t : all_tasks_)
        if (t->state != TaskState::FINISHED) return false;
    return true;
}
