add_executable(labX src/main.cpp)
target_link_libraries(labX PRIVATE Threads::Threads psapi)
