cmake_minimum_required(VERSION 3.20)
project(Lab5)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Server Server.cpp Common.h EmployeeFile.h Synchronization.h)
add_executable(Client Client.cpp Common.h)

add_dependencies(Server Client)

if(MINGW)
    target_link_options(Server PRIVATE -static-libgcc -static-libstdc++)
    target_link_options(Client PRIVATE -static-libgcc -static-libstdc++)

    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(target Server Client)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${MINGW_BIN_DIR}/libwinpthread-1.dll"
                "$<TARGET_FILE_DIR:${target}>"
            VERBATIM
        )
    endforeach()
endif()

target_link_libraries(Server PRIVATE ws2_32)
target_link_libraries(Client PRIVATE ws2_32)