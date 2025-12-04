cmake_minimum_required(VERSION 3.14)
project(NPCBattleSimulator VERSION 1.0.0 LANGUAGES CXX)

# Настройка стандарта C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Загружаем GoogleTest
include(FetchContent)
    
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.0
    TLS_VERIFY false
)
    
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Основная программа
add_executable(npc_battle 
    ../main.cpp
    ../src/npc.cpp
    ../src/outlaw.cpp
    ../src/orc.cpp
    ../src/werewolf.cpp
)

# Тесты
add_executable(npc_tests 
    tests.cpp
    ../src/npc.cpp
    ../src/outlaw.cpp
    ../src/orc.cpp
    ../src/werewolf.cpp
)

# Включаем директории
target_include_directories(npc_battle PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(npc_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Линкуем тесты с GoogleTest
target_link_libraries(npc_tests 
    PRIVATE 
    gtest_main
)

# Добавляем тесты в CTest
include(GoogleTest)
gtest_discover_tests(npc_tests)