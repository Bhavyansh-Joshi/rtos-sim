cmake_minimum_required(VERSION 3.20)
project(rtos_sim VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(include)

add_executable(rtos_sim
    src/main.cpp
    src/Task.cpp
    src/Scheduler.cpp
    src/ResourceManager.cpp
)
