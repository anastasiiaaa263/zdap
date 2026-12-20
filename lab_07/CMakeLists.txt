cmake_minimum_required(VERSION 3.16)
project(lab7_face_detection LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui videoio dnn)
find_package(Threads REQUIRED)

add_executable(lab7
    src/main.cpp
    src/CameraProvider.cpp
    src/KeyProcessor.cpp
    src/FrameProcessor.cpp
    src/MouseHandler.cpp
    src/InfoOverlay.cpp
    src/Display.cpp
    src/FaceDetector.cpp
)
target_include_directories(lab7 PRIVATE include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(lab7 PRIVATE ${OpenCV_LIBS} Threads::Threads)
target_compile_options(lab7 PRIVATE -Wall -Wextra)
