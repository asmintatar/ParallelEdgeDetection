cmake_minimum_required(VERSION 3.16)

project(ParallelEdgeDetection LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_OPENMP "Build the OpenMP executable" ON)
option(BUILD_MPI "Build the MPI executable" ON)

# --- OpenCV ---
find_package(OpenCV REQUIRED)
message(STATUS "OpenCV FOUND: ${OpenCV_VERSION}")

if(BUILD_OPENMP)
    find_package(OpenMP REQUIRED)
    message(STATUS "OpenMP FOUND")
endif()

if(BUILD_MPI)
    find_package(MPI REQUIRED)
    message(STATUS "MPI FOUND")
endif()

# --- SERIAL: Zemzem ---
add_executable(serial
    serial/main.cpp
    common/image_utils.cpp
)

target_include_directories(serial PRIVATE ${OpenCV_INCLUDE_DIRS})

target_link_libraries(serial PRIVATE
    ${OpenCV_LIBS}
)

if(BUILD_OPENMP)
    # --- OPENMP: Nursen ---
    add_executable(openmp
        openmp/main.cpp
        common/image_utils.cpp
    )

    target_include_directories(openmp PRIVATE ${OpenCV_INCLUDE_DIRS})

    target_link_libraries(openmp PRIVATE
        ${OpenCV_LIBS}
        OpenMP::OpenMP_CXX
    )
endif()

if(BUILD_MPI)
    # --- MPI: Asmin ---
    add_executable(mpi mpi/main.cpp)

    target_include_directories(mpi PRIVATE ${OpenCV_INCLUDE_DIRS})

    target_link_libraries(mpi PRIVATE
        ${OpenCV_LIBS}
        MPI::MPI_CXX
    )
endif()

# --- Compiler Optimization ---
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(serial PRIVATE -O2)
    if(BUILD_OPENMP)
        target_compile_options(openmp PRIVATE -O2)
    endif()
    if(BUILD_MPI)
        target_compile_options(mpi PRIVATE -O2)
    endif()
endif()
