add_executable(lab07_udp_server src/udp_server.cpp)
target_link_libraries(lab07_udp_server PRIVATE ws2_32)

add_executable(lab07_udp_client src/udp_client.cpp)
target_link_libraries(lab07_udp_client PRIVATE ws2_32)

add_executable(lab07_tcp_server src/tcp_server.cpp)
target_link_libraries(lab07_tcp_server PRIVATE ws2_32)

add_executable(lab07_tcp_client src/tcp_client.cpp)
target_link_libraries(lab07_tcp_client PRIVATE ws2_32)
