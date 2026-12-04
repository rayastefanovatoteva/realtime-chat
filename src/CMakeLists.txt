# common.c is used by the server, the client, adduser and the tests
add_library(common common.c)
target_include_directories(common PUBLIC ${PROJECT_SOURCE_DIR}/include)

find_package(Threads REQUIRED)

add_executable(server server.c)
target_link_libraries(server PRIVATE common Threads::Threads)

add_executable(client client.c)
target_link_libraries(client PRIVATE common Threads::Threads)

add_executable(adduser adduser.c)
target_link_libraries(adduser PRIVATE common)
