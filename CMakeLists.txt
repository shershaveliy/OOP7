cmake_minimum_required(VERSION 3.14)
project(SixProject)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(main src/npc.cpp src/orc.cpp src/outlaw.cpp src/werewolf.cpp main.cpp)

enable_testing()