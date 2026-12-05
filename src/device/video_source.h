// 设备层：只负责“把视频文件变成一帧帧 cv::Mat”，不做任何颜色判断。
#pragma once

#include <string>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

namespace device {

class VideoSource {
public:
    // 打开视频并读取基本信息；失败返回 false，并在内部记录原因。
    bool open(const std::string& path);
    // 读取下一帧；读完或解码失败返回 false。
    bool read(cv::Mat& frame);

    double fps() const { return fps_; }
    int width() const { return width_; }
    int height() const { return height_; }
    cv::Size size() const { return cv::Size(width_, height_); }
    long long frameCount() const { return frame_count_; }
    // 手机拍摄的视频常带旋转元数据，这里返回最终采用的角度（0/90/180/270）。
    int rotationDegrees() const { return rotation_degrees_; }

    void release();

private:
    cv::VideoCapture capture_;
    double fps_ = 0.0;
    int width_ = 0;
    int height_ = 0;
    long long frame_count_ = -1;
    int rotation_degrees_ = 0;  // 需要程序自己补转的角度
};

}  // namespace device