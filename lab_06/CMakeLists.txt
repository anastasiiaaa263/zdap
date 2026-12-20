cmake_minimum_required(VERSION 3.16)
project(lab6_opencv_camera LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui videoio)

add_executable(lab6
    src/main.cpp
    src/CameraProvider.cpp
    src/KeyProcessor.cpp
    src/FrameProcessor.cpp
    src/MouseHandler.cpp
    src/InfoOverlay.cpp
    src/Display.cpp
)
target_include_directories(lab6 PRIVATE include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(lab6 PRIVATE ${OpenCV_LIBS})
target_compile_options(lab6 PRIVATE -Wall -Wextra)
