#include "ResourceManager.hpp"
#include <stdexcept>

int ResourceManager::create_resource(const std::string& name) {
    int id = next_id_++;
    resources_[id] = Resource{id, name, nullptr, {}};
    return id;
}

bool ResourceManager::acquire(int rid, std::shared_ptr<Task> task) {
    auto& r = resources_.at(rid);
    if (!r.owner) {
        r.owner = task;
        task->resource_held = rid;
        return true;
    }
    r.wait_queue.push(task);
    task->resource_waiting_for = rid;
    task->state = TaskState::BLOCKED;
    return false;
}

void ResourceManager::release(int rid, std::shared_ptr<Task> task) {
    auto& r = resources_.at(rid);
    if (r.owner != task) return;
    task->resource_held = -1;
    if (!r.wait_queue.empty()) {
        auto next = r.wait_queue.front();
        r.wait_queue.pop();
        r.owner = next;
        next->resource_held = rid;
        next->resource_waiting_for = -1;
        next->state = TaskState::READY;
    } else {
        r.owner = nullptr;
    }
}

const Resource& ResourceManager::get(int rid) const {
    return resources_.at(rid);
}
