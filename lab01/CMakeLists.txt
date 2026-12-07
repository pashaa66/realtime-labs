add_executable(lab01_1 src/lab01_1.cpp)
add_executable(lab01_2 src/lab01_2.cpp)
add_executable(lab01_3 src/lab01_3.cpp)

if (TARGET lab01_3)
    target_link_libraries(lab01_3 PRIVATE Threads::Threads)
endif()
