#include "tool/output_writer.h"

#include <iostream>

#include <opencv2/imgcodecs.hpp>

namespace tool {

cv::VideoWriter openWriter(const std::string& path, double fps, const cv::Size& frame_size)
{
    // 'mp4v' 为 MPEG-4 Part 2，Linux 下 FFMPEG 后端可直接编码，播放器兼容性好。
    const int fourcc = cv::VideoWriter::fourcc('m', 'p', '4', 'v');
    cv::VideoWriter writer;
    writer.open(path, fourcc, fps, frame_size, true);

    if (!writer.isOpened()) {
        std::cerr << "[错误] 无法创建输出视频: " << path << "\n"
                  << "       请检查输出目录是否可写、OpenCV 是否带有 FFMPEG 编码支持。\n";
    }
    return writer;
}

bool saveImage(const std::string& path, const cv::Mat& image)
{
    if (image.empty()) {
        std::cerr << "[错误] 待保存图像为空: " << path << "\n";
        return false;
    }
    if (!cv::imwrite(path, image)) {
        std::cerr << "[错误] 保存图片失败: " << path << "\n";
        return false;
    }
    std::cout << "[输出] 图片已保存: " << path << "\n";
    return true;
}

}  // namespace tool