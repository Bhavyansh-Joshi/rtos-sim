#include "Scheduler.hpp"
#include "SimClock.hpp"
#include <memory>

uint64_t SimClock::tick = 0;

int main() {
    Scheduler scheduler;

    auto t1 = std::make_shared<Task>(0, "LowPrio",  Priority::LOW, 6);
    auto t2 = std::make_shared<Task>(1, "MidPrio",  Priority::MEDIUM, 4);
    auto t3 = std::make_shared<Task>(2, "HighPrio", Priority::HIGH, 2);

    scheduler.add_task(t1);
    scheduler.add_task(t2);
    scheduler.add_task(t3);

    while (!scheduler.all_done()) {
        scheduler.tick();
    }

    return 0;
}
