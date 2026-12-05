#include "algorithm/contour_filter.h"

#include <algorithm>

#include <opencv2/imgproc.hpp>

#include "config/detection_config.h"

namespace algorithm {

namespace {

// 标签文字加一层深色底板，避免在浅色木纹上看不清。
void drawLabel(cv::Mat& canvas, const std::string& text, const cv::Point& top_left,
               const cv::Scalar& color)
{
    int baseline = 0;
    const cv::Size text_size = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX,
                                               detection_config::label_font_scale,
                                               detection_config::label_thickness, &baseline);

    // 标签放在框的上方；贴到画面顶部时改放到框内顶部。
    int y = top_left.y - 8;
    if (y - text_size.height < 0) {
        y = top_left.y + text_size.height + 8;
    }
    const int x = top_left.x;

    const cv::Rect plate(x - 4, y - text_size.height - 4,
                         text_size.width + 8, text_size.height + baseline + 8);
    const cv::Rect canvas_rect(0, 0, canvas.cols, canvas.rows);
    cv::rectangle(canvas, plate & canvas_rect, cv::Scalar(0, 0, 0), cv::FILLED);

    cv::putText(canvas, text, cv::Point(x, y), cv::FONT_HERSHEY_SIMPLEX,
                detection_config::label_font_scale, color,
                detection_config::label_thickness, cv::LINE_AA);
}

}  // namespace

std::vector<Detection> findTargets(const cv::Mat& mask, const model::ColorRange& range)
{
    std::vector<Detection> detections;
    if (mask.empty()) {
        return detections;
    }

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    const double frame_area = static_cast<double>(mask.cols) * static_cast<double>(mask.rows);
    const double max_area = frame_area * detection_config::max_area_ratio;

    for (const auto& contour : contours) {
        const double area = cv::contourArea(contour);
        if (area < detection_config::min_area_px || area > max_area) {
            continue;  // 小面积噪声 / 异常大面积
        }

        const cv::Rect box = cv::boundingRect(contour);
        if (box.width <= 0 || box.height <= 0) {
            continue;
        }

        Detection detection;
        detection.label = range.label;
        detection.box = box;
        detection.area = area;
        detection.draw_bgr = range.draw_bgr;
        detections.push_back(detection);
    }

    // 按面积从大到小排序，绘制时大目标先画、小目标后画，标签不易互相遮挡。
    std::sort(detections.begin(), detections.end(),
              [](const Detection& a, const Detection& b) { return a.area > b.area; });
    return detections;
}

void drawDetections(cv::Mat& canvas, const std::vector<Detection>& detections)
{
    if (canvas.empty()) {
        return;
    }

    for (const auto& detection : detections) {
        cv::rectangle(canvas, detection.box, detection.draw_bgr,
                      detection_config::box_thickness);
        drawLabel(canvas, detection.label, detection.box.tl(), detection.draw_bgr);
    }
}

}  // namespace algorithm