// 算法层（轮廓部分）：findContours -> contourArea 过滤 -> boundingRect 外接矩形。
#pragma once

#include <string>
#include <vector>

#include <opencv2/core.hpp>

#include "model/color_range.h"

namespace algorithm {

// 一个检测目标：类别、外接矩形、轮廓面积、绘制颜色。
struct Detection {
    std::string label;
    cv::Rect box;
    double area = 0.0;
    cv::Scalar draw_bgr;
};

// 从单通道掩码中提取目标框。
// 面积上限由画面大小换算，避免硬编码像素值。
std::vector<Detection> findTargets(const cv::Mat& mask,
                                   const model::ColorRange& range);

// 在彩色帧上按类别颜色绘制外接矩形与类别标签。
void drawDetections(cv::Mat& canvas, const std::vector<Detection>& detections);

}  // namespace algorithm