#include "ResourceManager.hpp"
#include <iostream>
#include <stdexcept>

int ResourceManager::create_resource(const std::string& name) {
    int id = next_id_++;
    resources_[id] = Resource{id, name, nullptr, {}};
    return id;
}

void ResourceManager::apply_pip(std::shared_ptr<Task> owner,
                                 std::shared_ptr<Task> waiter) {
    if (waiter->priority > owner->priority) {
        std::cout << "  [PIP] Boosting " << owner->name
                  << " from prio=" << static_cast<int>(owner->priority)
                  << " to prio=" << static_cast<int>(waiter->priority) << "\n";
        owner->priority = waiter->priority;
    }
}

bool ResourceManager::acquire(int rid, std::shared_ptr<Task> task) {
    auto& r = resources_.at(rid);
    if (!r.owner) {
        r.owner             = task;
        task->resource_held = rid;
        return true;
    }
    r.wait_queue.push(task);
    task->resource_waiting_for = rid;
    task->state                = TaskState::BLOCKED;

    if (pip_enabled_) apply_pip(r.owner, task);

    return false;
}

std::shared_ptr<Task> ResourceManager::release(int rid,
                                                std::shared_ptr<Task> task) {
    auto& r = resources_.at(rid);
    if (r.owner != task) return nullptr;

    // restore original priority after releasing
    task->priority    = task->base_priority;
    task->resource_held = -1;

    if (!r.wait_queue.empty()) {
        auto next = r.wait_queue.front();
        r.wait_queue.pop();
        r.owner                    = next;
        next->resource_held        = rid;
        next->resource_waiting_for = -1;
        next->state                = TaskState::READY;
        ++next->script_index;
        return next;
    }

    r.owner = nullptr;
    return nullptr;
}

const Resource& ResourceManager::get(int rid) const {
    return resources_.at(rid);
}
