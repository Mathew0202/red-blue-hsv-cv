cmake_minimum_required(VERSION 3.16)
project(red_blue_video_detection LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# 视频读写需要 videoio，掩码与轮廓需要 imgproc，图片输出需要 imgcodecs
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs videoio)

add_executable(color_mask_demo
    src/main.cpp
    src/model/color_range.cpp
    src/algorithm/color_segment.cpp
    src/algorithm/contour_filter.cpp
    src/device/video_source.cpp
    src/tool/output_writer.cpp
)

target_include_directories(color_mask_demo PRIVATE src)
target_link_libraries(color_mask_demo PRIVATE ${OpenCV_LIBS})