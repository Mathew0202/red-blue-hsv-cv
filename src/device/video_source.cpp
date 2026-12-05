#include "device/video_source.h"

#include <cmath>
#include <iostream>

#include <opencv2/imgproc.hpp>

namespace device {

bool VideoSource::open(const std::string& path)
{
    // 优先使用 FFMPEG 后端解码 MP4；不可用时回退到默认后端。
    if (!capture_.open(path, cv::CAP_FFMPEG)) {
        capture_.release();
        capture_.open(path);
    }

    if (!capture_.isOpened()) {
        std::cerr << "[错误] 无法打开输入视频: " << path << "\n"
                  << "       请检查文件是否存在、扩展名是否正确、OpenCV 是否带有视频解码支持。\n";
        return false;
    }

    fps_ = capture_.get(cv::CAP_PROP_FPS);
    width_ = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH));
    height_ = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT));
    frame_count_ = static_cast<long long>(capture_.get(cv::CAP_PROP_FRAME_COUNT));

    if (width_ <= 0 || height_ <= 0) {
        std::cerr << "[错误] 视频尺寸读取失败，宽=" << width_ << " 高=" << height_ << "\n";
        return false;
    }

    // 个别容器不写帧率，退化为 30 FPS，保证输出视频仍可正常播放。
    if (fps_ <= 1.0 || fps_ > 240.0) {
        std::cerr << "[警告] 视频帧率异常(" << fps_ << ")，按 30 FPS 处理。\n";
        fps_ = 30.0;
    }

    // ---- 方向校正 ----
    // 手机竖拍/倒拍会在容器里写入旋转元数据。部分 OpenCV 版本会自动应用，
    // 部分只在属性里报告而不转帧；这里显式判断，保证任何后端拿到的都是“正常观看方向”。
    const int meta = static_cast<int>(std::lround(capture_.get(cv::CAP_PROP_ORIENTATION_META)));
    const bool auto_applied = capture_.get(cv::CAP_PROP_ORIENTATION_AUTO) > 0.5;

    rotation_degrees_ = auto_applied ? 0 : ((meta % 360) + 360) % 360;
    rotation_degrees_ = (rotation_degrees_ / 90) * 90;

    if (rotation_degrees_ == 90 || rotation_degrees_ == 270) {
        std::swap(width_, height_);  // 旋转 90/270 会交换宽高
    }
    if (rotation_degrees_ != 0) {
        std::cout << "[信息] 视频带旋转元数据 " << meta
                  << "°，后端未自动应用，程序将补转 " << rotation_degrees_ << "°。\n";
    }

    return true;
}

bool VideoSource::read(cv::Mat& frame)
{
    if (!capture_.isOpened()) {
        return false;
    }
    if (!capture_.read(frame) || frame.empty()) {
        return false;
    }

    switch (rotation_degrees_) {
        case 90:
            cv::rotate(frame, frame, cv::ROTATE_90_CLOCKWISE);
            break;
        case 180:
            cv::rotate(frame, frame, cv::ROTATE_180);
            break;
        case 270:
            cv::rotate(frame, frame, cv::ROTATE_90_COUNTERCLOCKWISE);
            break;
        default:
            break;
    }
    return true;
}

void VideoSource::release()
{
    if (capture_.isOpened()) {
        capture_.release();
    }
}

}  // namespace device