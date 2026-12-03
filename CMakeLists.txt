cmake_minimum_required(VERSION 3.16)

project(ParallelEdgeDetection LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- OpenCV ---
find_package(OpenCV REQUIRED)
message(STATUS "OpenCV FOUND: ${OpenCV_VERSION}")

# --- OpenMP ---
find_package(OpenMP REQUIRED)
message(STATUS "OpenMP FOUND")

# --- MPI ---
find_package(MPI REQUIRED)
message(STATUS "MPI FOUND")

# --- SERIAL: Zemzem ---
add_executable(serial serial/main.cpp)

target_include_directories(serial PRIVATE ${OpenCV_INCLUDE_DIRS})

target_link_libraries(serial PRIVATE
    ${OpenCV_LIBS}
)

# --- OPENMP: Nursen ---
add_executable(openmp openmp/main.cpp)

target_include_directories(openmp PRIVATE ${OpenCV_INCLUDE_DIRS})

target_link_libraries(openmp PRIVATE
    ${OpenCV_LIBS}
    OpenMP::OpenMP_CXX
)

# --- MPI: Asmin ---
add_executable(mpi mpi/main.cpp)

target_include_directories(mpi PRIVATE ${OpenCV_INCLUDE_DIRS})

target_link_libraries(mpi PRIVATE
    ${OpenCV_LIBS}
    MPI::MPI_CXX
)

# --- Compiler Optimization ---
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(serial PRIVATE -O2)
    target_compile_options(openmp PRIVATE -O2)
    target_compile_options(mpi PRIVATE -O2)
endif()
