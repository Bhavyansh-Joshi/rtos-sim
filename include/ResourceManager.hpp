#pragma once
#include "Task.hpp"
#include <unordered_map>
#include <queue>
#include <memory>
#include <string>

struct Resource {
    int                               id;
    std::string                       name;
    std::shared_ptr<Task>             owner;
    std::queue<std::shared_ptr<Task>> wait_queue;
};

class ResourceManager {
public:
    explicit ResourceManager(bool pip_enabled = false)
        : pip_enabled_(pip_enabled) {}

    int                   create_resource(const std::string& name);
    bool                  acquire(int resource_id, std::shared_ptr<Task> task);
    std::shared_ptr<Task> release(int resource_id, std::shared_ptr<Task> task);
    const Resource&       get(int resource_id) const;

private:
    std::unordered_map<int, Resource> resources_;
    int  next_id_    = 0;
    bool pip_enabled_;

    void apply_pip(std::shared_ptr<Task> owner,
                   std::shared_ptr<Task> waiter);
};
