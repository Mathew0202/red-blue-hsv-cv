// 算法层（颜色部分）：BGR 帧 -> HSV -> inRange -> 红色双区间合并 -> 形态学去噪。
// 不负责读写文件，也不负责画框。
#pragma once

#include <opencv2/core.hpp>

#include "model/color_range.h"

namespace algorithm {

// 一帧的两张掩码，尺寸与输入帧一致，类型 CV_8UC1（0 / 255）。
struct MaskPair {
    cv::Mat red_mask;
    cv::Mat blue_mask;
};

// 对 HSV 图像执行一次 inRange，得到单区间掩码。
cv::Mat buildMask(const cv::Mat& hsv, const model::ColorRange& range);

// 开运算去白点、闭运算连通被贴纸切碎的同一目标。
cv::Mat refineMask(const cv::Mat& raw_mask);

// 完整流程：BGR -> HSV -> 红（双区间 OR）+ 蓝 -> 各自形态学去噪。
MaskPair buildColorMasks(const cv::Mat& bgr_frame, const model::ColorConfig& config);

}  // namespace algorithm