#include "Scheduler.hpp"
#include "ResourceManager.hpp"
#include "SimClock.hpp"
#include <memory>
#include <iostream>

uint64_t SimClock::tick = 0;

void run_scenario(const std::string& label, bool pip) {
    SimClock::tick = 0;
    std::cout << "\n========================================\n";
    std::cout << label << "\n";
    std::cout << "========================================\n";

    ResourceManager rm(pip);
    Scheduler       scheduler;

    int res = rm.create_resource("SharedBuffer");
    scheduler.set_resource_manager(&rm);

    // LowPrio: acquires resource, holds it for 3 ticks, releases
    auto low = std::make_shared<Task>(0, "LowPrio", Priority::LOW,
        std::vector<Action>{
            {ActionType::ACQUIRE,  res},
            {ActionType::EXECUTE, -1},
            {ActionType::EXECUTE, -1},
            {ActionType::EXECUTE, -1},
            {ActionType::RELEASE,  res},
            {ActionType::EXECUTE, -1},
        });

    // MidPrio: arrives at tick 2, no resource interest, just executes
    auto mid = std::make_shared<Task>(1, "MidPrio", Priority::MEDIUM,
        std::vector<Action>{
            {ActionType::EXECUTE, -1},
            {ActionType::EXECUTE, -1},
            {ActionType::EXECUTE, -1},
            {ActionType::EXECUTE, -1},
        });

    // HighPrio: arrives at tick 2, tries to acquire resource LowPrio holds
    auto high = std::make_shared<Task>(2, "HighPrio", Priority::HIGH,
        std::vector<Action>{
            {ActionType::EXECUTE, -1},
            {ActionType::ACQUIRE,  res},
            {ActionType::EXECUTE, -1},
            {ActionType::RELEASE,  res},
        });

    scheduler.add_task(low);
    scheduler.add_task_at(2, mid);
    scheduler.add_task_at(2, high);

    while (!scheduler.all_done()) {
        scheduler.tick();
    }
}

int main() {
    run_scenario("SCENARIO 1: Priority Inversion  (PIP disabled)", false);
    run_scenario("SCENARIO 2: Priority Inheritance (PIP enabled) ", true);
    return 0;
}
