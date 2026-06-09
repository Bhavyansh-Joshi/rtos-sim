# RTOS Scheduler Simulator

A tick-driven, preemptive priority scheduler simulator written in modern C++17.  
Built to demonstrate core RTOS concepts found in production systems like **QNX** and **AUTOSAR** — without an actual kernel.

---

## Why This Project Exists

Most RTOS schedulers are black boxes. This simulator makes the internals visible — every tick, every preemption, every block and unblock — so the behavior of a real-time scheduler can be observed, reasoned about, and demonstrated.

The headline feature is a **live demonstration of priority inversion and its fix via Priority Inheritance Protocol (PIP)** — the same class of bug that caused the Mars Pathfinder mission to reset in 1997.

---

## Concepts Demonstrated

| Concept | Description |
|---|---|
| **Preemptive Scheduling** | Higher priority tasks immediately displace lower priority ones |
| **Fixed Priority Queues** | Three priority levels: LOW, MEDIUM, HIGH — round-robin within each |
| **Resource Manager** | Tasks acquire and release named resources; contention causes blocking |
| **Priority Inversion** | A HIGH task blocked behind a LOW task while MEDIUM runs freely |
| **Priority Inheritance (PIP)** | Owner of a contested resource is temporarily boosted to prevent inversion |
| **Deferred Task Admission** | Tasks can arrive mid-simulation at a specified tick |
| **Scripted Task Behavior** | Each task declares a sequence of actions (EXECUTE / ACQUIRE / RELEASE) |

---

## Architecture

```
┌─────────────────────────────────────────┐
│              Simulation Core            │
│         tick-driven, virtual clock      │
├────────────────┬────────────────────────┤
│   Scheduler    │   Task Control Blocks  │
│  3 priority    │   ready queues         │
│  levels        │   blocked state        │
├────────────────┴────────────────────────┤
│            Resource Manager             │
│   named resources, ownership tracking  │
│   wait queues, Priority Inheritance     │
├─────────────────────────────────────────┤
│          SimClock / Trace Output        │
│        tick-stamped console log         │
└─────────────────────────────────────────┘
```

### File Structure

```
rtos-scheduler-sim/
├── include/
│   ├── Task.hpp             # TCB: state, priority, action script
│   ├── Scheduler.hpp        # Preemptive scheduler interface
│   ├── ResourceManager.hpp  # Resource ownership + PIP
│   └── SimClock.hpp         # Global virtual tick counter
├── src/
│   ├── Task.cpp
│   ├── Scheduler.cpp        # tick(), preempt, admit, requeue
│   ├── ResourceManager.cpp  # acquire(), release(), PIP boost
│   └── main.cpp             # Two scenarios: inversion vs PIP
└── CMakeLists.txt
```

---

## Build Instructions

### Requirements
- GCC 10+ or Clang 12+ (C++17)
- CMake 3.20+
- Linux / macOS / MSYS2 on Windows

### Build

```bash
git clone https://github.com/YourUsername/rtos-scheduler-sim.git
cd rtos-scheduler-sim
mkdir build && cd build
cmake .. -G "Unix Makefiles"   # or "MinGW Makefiles" on Windows
make
./rtos_sim
```

---

## Output

The simulator runs two scenarios back to back.

### Scenario 1 — Priority Inversion (PIP disabled)

```
[Tick 0]  LowPrio  (prio=0) ACQUIRE(res=0) -> acquired
[Tick 1]  LowPrio  (prio=0) EXECUTE
[Tick 2]  HighPrio (prio=2) EXECUTE
[Tick 3]  HighPrio (prio=2) ACQUIRE(res=0) -> BLOCKED   ← HIGH blocks on LOW
[Tick 4]  MidPrio  (prio=1) EXECUTE                     ← MID runs freely
[Tick 5]  MidPrio  (prio=1) EXECUTE                        while HIGH waits
[Tick 6]  MidPrio  (prio=1) EXECUTE
[Tick 7]  MidPrio  (prio=1) EXECUTE
[Tick 8]  LowPrio  (prio=0) EXECUTE
[Tick 9]  LowPrio  (prio=0) EXECUTE
[Tick 10] LowPrio  (prio=0) RELEASE(res=0)
[Tick 11] HighPrio (prio=2) EXECUTE                     ← HIGH unblocks tick 11
[Tick 12] HighPrio (prio=2) RELEASE(res=0)
[Tick 13] LowPrio  (prio=0) EXECUTE
```

**HighPrio waited 8 ticks.** MidPrio — which had no interest in the resource — ran for 4 of those ticks. This is priority inversion.

---

### Scenario 2 — Priority Inheritance (PIP enabled)

```
[Tick 0]  LowPrio  (prio=0) ACQUIRE(res=0) -> acquired
[Tick 1]  LowPrio  (prio=0) EXECUTE
[Tick 2]  HighPrio (prio=2) EXECUTE
[Tick 3]  HighPrio (prio=2) ACQUIRE(res=0) -> BLOCKED
           [PIP] Boosting LowPrio from prio=0 to prio=2  ← boost applied
[Tick 4]  LowPrio  (prio=2) EXECUTE                      ← LOW beats MID
[Tick 5]  LowPrio  (prio=2) EXECUTE
[Tick 6]  LowPrio  (prio=2) RELEASE(res=0)
[Tick 7]  HighPrio (prio=2) EXECUTE                      ← HIGH unblocks tick 7
[Tick 8]  HighPrio (prio=2) RELEASE(res=0)
[Tick 9]  MidPrio  (prio=1) EXECUTE                      ← MID runs after HIGH
[Tick 10] MidPrio  (prio=1) EXECUTE
[Tick 11] MidPrio  (prio=1) EXECUTE
[Tick 12] MidPrio  (prio=1) EXECUTE
[Tick 13] LowPrio  (prio=0) EXECUTE
```

**HighPrio waited 4 ticks.** PIP boosted LowPrio so it could release the resource quickly. MidPrio was pushed to the end where it belongs.

---

## Priority Inversion — Visual Timeline

```
TICK        0    1    2    3    4    5    6    7    8    9   10   11   12   13
            │    │    │    │    │    │    │    │    │    │    │    │    │    │

WITHOUT PIP:
LowPrio     [ACQ][EXE]               [         EXE        ][REL][EXE]
MidPrio                         [EXE][EXE][EXE][EXE]
HighPrio               [EXE][BLK]                          [EXE][REL]
                                 ^^^^^^^^^^^^^^^^^^^^
                                 HighPrio starved here (8 ticks)

WITH PIP:
LowPrio     [ACQ][EXE]          [EXE][EXE][REL][EXE]
MidPrio                                        [EXE][EXE][EXE][EXE]
HighPrio               [EXE][BLK]         [EXE][REL]
                                 ^^^^^^^^
                                 HighPrio starved here (4 ticks only)
```

---

## Key Design Decisions

**Tick-driven, not thread-driven.** Tasks are not OS threads. Everything runs inside a single `Scheduler::tick()` loop. This mirrors how a real RTOS kernel dispatches work and makes behavior fully deterministic and inspectable.

**Scripted task actions.** Each task declares its behavior upfront as a sequence of `EXECUTE`, `ACQUIRE`, and `RELEASE` actions. This decouples task intent from scheduler policy — the same task script produces different outcomes depending on whether PIP is enabled.

**PIP is opt-in per ResourceManager instance.** This lets both scenarios run with identical task scripts, isolating the effect of the protocol change.

---

## Relevance to Production RTOS

| This Simulator | QNX / AUTOSAR Equivalent |
|---|---|
| `Scheduler::tick()` | Kernel timer interrupt handler |
| `TaskState::BLOCKED` | `pthread_mutex_lock()` blocking |
| `ResourceManager` | QNX Resource Manager framework |
| Priority Inheritance | `PTHREAD_PRIO_INHERIT` mutex protocol |
| `SimClock` | `ClockCycles()` / `CLOCK_MONOTONIC` |

---

## Author

**Bhavyansh Joshi** — Embedded Software Engineer  
Automotive infotainment systems · QNX · AOSP Audio HAL · Adaptive AUTOSAR  
[linkedin.com/in/bhavyansh-j-swembedded](https://linkedin.com/in/bhavyansh-j-swembedded)
