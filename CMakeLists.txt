cmake_minimum_required(VERSION 3.16)
project(vision_hw LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 源码里有中文注释，MSVC 需要显式按 UTF-8 编译
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 让 CMake 能找到 OpenCV：优先用 -DOpenCV_DIR，其次环境变量，最后用本机实际路径
if(NOT OpenCV_DIR)
    if(DEFINED ENV{OpenCV_DIR})
        set(OpenCV_DIR "$ENV{OpenCV_DIR}")
    else()
        set(OpenCV_DIR "D:/opencv/opencv/build")
    endif()
endif()

find_package(OpenCV REQUIRED)
message(STATUS "OpenCV ${OpenCV_VERSION} at ${OpenCV_DIR}")

add_executable(vision_hw main.cpp)
target_include_directories(vision_hw PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(vision_hw PRIVATE ${OpenCV_LIBS})

# 把源码根目录编译进程序，图片路径以它为基准。
# 否则 VS 的 CMake 工程会在 out/build/x64-Debug/ 下执行，
# 代码里的相对路径 images/xxx.jpg 就会找不到文件。
target_compile_definitions(vision_hw PRIVATE
    PROJECT_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# 顺带把调试工作目录也设成源码根目录（部分 VS 版本会忽略，所以上面那行才是关键）
set_target_properties(vision_hw PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
