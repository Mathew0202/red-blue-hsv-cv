// 模型层：只描述“是什么颜色、画什么颜色的框”，不做任何图像处理。
#pragma once

#include <string>

#include <opencv2/core.hpp>

namespace model {

// 一个颜色范围：名称 + HSV 上下界 + 绘制框使用的 BGR 颜色。
struct ColorRange {
    std::string label;    // 目标类别名："red" / "blue"
    cv::Scalar lower;     // HSV 下界
    cv::Scalar upper;     // HSV 上界
    cv::Scalar draw_bgr;  // 外接矩形颜色，与类别严格对应
};

// 红色需要两段范围，蓝色一段，因此用三个 ColorRange 组合成一套配置。
struct ColorConfig {
    ColorRange red_low;
    ColorRange red_high;
    ColorRange blue;
};

// 由 detection_config.h 中的常量构造一套完整配置。
ColorConfig makeColorConfig();

}  // namespace model