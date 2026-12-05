#include "algorithm/color_segment.h"

#include <opencv2/imgproc.hpp>

#include "config/detection_config.h"

namespace algorithm {

cv::Mat buildMask(const cv::Mat& hsv, const model::ColorRange& range)
{
    cv::Mat mask;
    cv::inRange(hsv, range.lower, range.upper, mask);
    return mask;
}

cv::Mat refineMask(const cv::Mat& raw_mask)
{
    if (raw_mask.empty()) {
        return cv::Mat();
    }

    const cv::Mat open_kernel = cv::getStructuringElement(
        cv::MORPH_RECT, cv::Size(detection_config::open_ksize, detection_config::open_ksize));
    const cv::Mat close_kernel = cv::getStructuringElement(
        cv::MORPH_RECT, cv::Size(detection_config::close_ksize, detection_config::close_ksize));

    cv::Mat opened;
    cv::morphologyEx(raw_mask, opened, cv::MORPH_OPEN, open_kernel);

    cv::Mat closed;
    cv::morphologyEx(opened, closed, cv::MORPH_CLOSE, close_kernel);
    return closed;
}

MaskPair buildColorMasks(const cv::Mat& bgr_frame, const model::ColorConfig& config)
{
    MaskPair result;
    if (bgr_frame.empty()) {
        return result;
    }

    cv::Mat hsv;
    cv::cvtColor(bgr_frame, hsv, cv::COLOR_BGR2HSV);

    // 红色：低端 + 高端各一张掩码，再按位或合并。
    const cv::Mat red_low_mask = buildMask(hsv, config.red_low);
    const cv::Mat red_high_mask = buildMask(hsv, config.red_high);

    cv::Mat red_raw;
    cv::bitwise_or(red_low_mask, red_high_mask, red_raw);

    result.red_mask = refineMask(red_raw);
    result.blue_mask = refineMask(buildMask(hsv, config.blue));
    return result;
}

}  // namespace algorithm