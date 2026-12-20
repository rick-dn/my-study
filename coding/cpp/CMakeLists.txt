cmake_minimum_required(VERSION 3.22)
project(my_cpp)

set(CMAKE_CXX_STANDARD 17)

# std::thread needs pthreads linked in on Linux/GCC
find_package(Threads REQUIRED)

# Shared code, linked into every program
add_library(serialport src/mavlink/SerialPort.cpp include/SerialPort.h)
target_include_directories(serialport PUBLIC include)

# Each of these files has its own main(), so each becomes its own executable
set(PROGRAMS
        src/mavlink/main.cpp
        src/mavlink/day1_stack_heap.cpp
        src/mavlink/day2_raw_pointers.cpp
        src/mavlink/day3_call_by_reference.cpp
        src/mavlink/day4_new_delete_leaks.cpp
        src/mavlink/day5_smart_pointers.cpp
        src/mavlink/day6_raii.cpp
        src/mavlink/day7_move_semantics.cpp
        src/mavlink/day12_file_descriptors.cpp
        src/mavlink/day13_fd_serial_port.cpp
        src/mavlink/UDPPort.cpp
        src/mavlink/day15_thread.cpp
        src/mavlink/day16_atomic.cpp
        src/mavlink/day17_mutex.cpp
        src/mavlink/day17_lock_guard.cpp
        src/mavlink/day18_cv.cpp
        src/mavlink/day19_thread_safe_queues.cpp
        src/containers/vectors_1.cpp
        src/containers/vectors_2.cpp
        src/containers/vectors_3.cpp
        src/containers/vectors_4.cpp
        src/containers/vectors_5.cpp
        src/containers/vectors_6.cpp
        src/containers/vectors_7.cpp
        src/pointers/pointers_1.cpp
        src/pointers/pointers_2.cpp
        src/pointers/pointers_3.cpp
        src/pointers/pointers_4.cpp
        src/pointers/pointers_5.cpp
        src/pointers/pointers_6.cpp
        src/pointers/pointers_7.cpp
        src/pointers/pointers_8.cpp
        src/pointers/pointers_9.cpp
        src/pointers/pointers_10.cpp
        src/pointers/pointers_11.cpp
        src/pointers/smart_pointers_1.cpp
        src/pointers/smart_pointers_2.cpp
        src/pointers/smart_pointers_3.cpp
        src/pointers/smart_pointers_4.cpp
        src/pointers/smart_pointers_5.cpp
        src/concurrency/concurrency_1.cpp
        src/concurrency/concurrency_2.cpp
        src/concurrency/concurrency_3.cpp
        src/concurrency/concurrency_4.cpp
        src/concurrency/concurrency_5.cpp
        src/concurrency/concurrency_6.cpp
        src/concurrency/concurrency_7.cpp)

foreach(src ${PROGRAMS})
    get_filename_component(name ${src} NAME_WE)   # day6_raii.cpp -> day6_raii
    add_executable(${name} ${src})
    target_link_libraries(${name} PRIVATE serialport Threads::Threads)
endforeach()

# main.cpp keeps its old executable name
set_target_properties(main PROPERTIES OUTPUT_NAME mavlink)
