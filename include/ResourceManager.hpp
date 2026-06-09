#pragma once
#include "Task.hpp"
#include <unordered_map>
#include <queue>
#include <memory>
#include <string>

struct Resource {
    int id;
    std::string name;
    std::shared_ptr<Task> owner;   // nullptr = free
    std::queue<std::shared_ptr<Task>> wait_queue;
};

class ResourceManager {
public:
    int  create_resource(const std::string& name);
    bool acquire(int resource_id, std::shared_ptr<Task> task);  // false = blocked
    void release(int resource_id, std::shared_ptr<Task> task);
    const Resource& get(int resource_id) const;

private:
    std::unordered_map<int, Resource> resources_;
    int next_id_ = 0;
};
