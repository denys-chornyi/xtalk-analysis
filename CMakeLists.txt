cmake_minimum_required(VERSION 3.13)
project(xtalk-analysis)
set(CMAKE_CXX_STANDARD 23) # comprun-tum.sh specifies gnu++17, but does not compile

set(CMAKE_THREAD_PREFER_PTHREAD TRUE)
set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)

aux_source_directory(ONoC/ OnOCFiles)
set(
        SOURCE_FILES main.cpp ${OnOCFiles} libs/tinyxml2/tinyxml2.cpp
)

add_executable(xtalk-analysis ${SOURCE_FILES})
target_compile_options(xtalk-analysis PRIVATE -m64 -Ofast -g)
target_link_libraries(xtalk-analysis Threads::Threads m) # m = Math Library