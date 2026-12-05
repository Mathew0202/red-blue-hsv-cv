// 工具层：视频写出与图片保存，统一在这里处理“写失败”的情况。
#pragma once

#include <string>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

namespace tool {

// 用 mp4v 编码创建输出视频；帧率与尺寸应与输入一致。
cv::VideoWriter openWriter(const std::string& path, double fps, const cv::Size& frame_size);

// 保存单张图片，返回是否成功。
bool saveImage(const std::string& path, const cv::Mat& image);

}  // namespace tool