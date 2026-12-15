add_executable(lab02 src/main.cpp)
add_executable(lab02_nomutex src/main.cpp)

target_link_libraries(lab02 PRIVATE Threads::Threads)
target_link_libraries(lab02_nomutex PRIVATE Threads::Threads)

target_compile_definitions(lab02_nomutex PRIVATE LAB02_NOMUTEX)
