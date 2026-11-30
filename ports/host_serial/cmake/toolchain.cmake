# Native build for x86 hosts (Linux) talking to the car through a serial / USB K-line adapter
set(CMAKE_C_COMPILER gcc)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# the keep-alive thread and the requests can run on two cores at once: real fence in LIBOBD2_BARRIER
add_compile_definitions(LIBOBD2_MULTICORE)
