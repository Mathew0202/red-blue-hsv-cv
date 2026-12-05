// 入口层：只做流程编排、参数解析、统计与错误提示。
// 具体职责分别落在 device / model / algorithm / tool 四层。
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "algorithm/color_segment.h"
#include "algorithm/contour_filter.h"
#include "config/detection_config.h"
#include "device/video_source.h"
#include "model/color_range.h"
#include "tool/output_writer.h"

namespace fs = std::filesystem;

namespace {

void printUsage(const char* program)
{
    std::cout << "用法: " << program << " <输入视频路径> <输出目录>\n"
              << "示例: ./build/color_mask_demo input/final_assessment_red_blue.mp4 result\n";
}

// 在画面上叠加帧号与当前帧目标数量，便于逐帧复核。
void drawFrameInfo(cv::Mat& frame, long long frame_index, int red_count, int blue_count)
{
    const std::string text = "frame " + std::to_string(frame_index) +
                             "  red: " + std::to_string(red_count) +
                             "  blue: " + std::to_string(blue_count);

    cv::putText(frame, text, cv::Point(24, 48), cv::FONT_HERSHEY_SIMPLEX, 1.0,
                cv::Scalar(0, 0, 0), 6, cv::LINE_AA);
    cv::putText(frame, text, cv::Point(24, 48), cv::FONT_HERSHEY_SIMPLEX, 1.0,
                cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc != 3) {
        printUsage(argv[0]);
        return 2;  // 参数错误
    }

    const fs::path input_path = argv[1];
    const fs::path output_dir = argv[2];

    // ---------------- 1. 打开输入视频 ----------------
    device::VideoSource source;
    if (!source.open(input_path.string())) {
        std::cerr << "[失败] 输入视频打开失败，程序退出。\n";
        return 1;
    }

    std::cout << "[信息] 输入视频: " << input_path.string() << "\n"
              << "[信息] 分辨率: " << source.width() << "x" << source.height()
              << "，帧率: " << source.fps()
              << "，总帧数: " << source.frameCount() << "\n";

    // ---------------- 2. 准备输出目录 ----------------
    std::error_code error;
    fs::create_directories(output_dir, error);
    if (error) {
        std::cerr << "[失败] 无法创建输出目录: " << output_dir.string()
                  << " (" << error.message() << ")\n";
        return 1;
    }

    const fs::path video_path = output_dir / "red_blue_annotated.mp4";
    const fs::path red_mask_path = output_dir / "red_mask_sample.png";
    const fs::path blue_mask_path = output_dir / "blue_mask_sample.png";
    const fs::path keyframe_path = output_dir / "keyframe_result.jpg";

    // ---------------- 3. 创建输出视频（帧率与尺寸跟输入一致）----------------
    cv::VideoWriter writer = tool::openWriter(video_path.string(), source.fps(), source.size());
    if (!writer.isOpened()) {
        std::cerr << "[失败] 输出视频创建失败，程序退出。\n";
        return 1;
    }

    const model::ColorConfig config = model::makeColorConfig();

    const long long total_frames = source.frameCount();
    const long long sample_index = static_cast<long long>(
        std::llround(detection_config::sample_frame_ratio * static_cast<double>(total_frames)));

    // 5% / 25% / 50% / 75% / 95% 抽查点，用于终端输出可复核的检测统计。
    std::vector<long long> check_indices;
    for (double ratio : detection_config::sample_ratios) {
        check_indices.push_back(static_cast<long long>(std::llround(ratio * static_cast<double>(total_frames))));
    }

    // ---------------- 4. 逐帧处理 ----------------
    long long frame_index = 0;
    long long total_red = 0;
    long long total_blue = 0;
    long long frames_without_target = 0;
    double max_red_area = 0.0;
    double max_blue_area = 0.0;
    bool mask_saved = false;
    bool keyframe_saved = false;

    cv::Mat frame;
    while (source.read(frame)) {
        // 4.1 颜色分割：BGR -> HSV -> 红（双区间 OR）/ 蓝掩码
        const algorithm::MaskPair masks = algorithm::buildColorMasks(frame, config);

        // 4.2 轮廓分析：面积过滤 + 外接矩形
        const std::vector<algorithm::Detection> red_targets =
            algorithm::findTargets(masks.red_mask, config.red_low);
        const std::vector<algorithm::Detection> blue_targets =
            algorithm::findTargets(masks.blue_mask, config.blue);

        // 4.3 按类别颜色绘制外接矩形
        cv::Mat annotated = frame.clone();
        algorithm::drawDetections(annotated, red_targets);
        algorithm::drawDetections(annotated, blue_targets);
        drawFrameInfo(annotated, frame_index,
                      static_cast<int>(red_targets.size()),
                      static_cast<int>(blue_targets.size()));

        for (const auto& target : red_targets) {
            max_red_area = std::max(max_red_area, target.area);
        }
        for (const auto& target : blue_targets) {
            max_blue_area = std::max(max_blue_area, target.area);
        }

        total_red += static_cast<long long>(red_targets.size());
        total_blue += static_cast<long long>(blue_targets.size());
        if (red_targets.empty() && blue_targets.empty()) {
            ++frames_without_target;
            std::cerr << "[提示] 第 " << frame_index << " 帧未检出红/蓝目标（可能全部离开画面或被遮挡）。\n";
        }

        // 4.4 保存掩码样图与关键帧结果图
        if (!mask_saved && frame_index >= sample_index) {
            mask_saved = tool::saveImage(red_mask_path.string(), masks.red_mask) &&
                         tool::saveImage(blue_mask_path.string(), masks.blue_mask);
        }
        if (!keyframe_saved && frame_index >= sample_index) {
            keyframe_saved = tool::saveImage(keyframe_path.string(), annotated);
        }

        // 4.5 抽查点统计，便于逐点复核
        if (std::find(check_indices.begin(), check_indices.end(), frame_index) != check_indices.end()) {
            std::cout << "[抽查] 第 " << frame_index << " 帧: 红框 "
                      << red_targets.size() << " 个, 蓝框 " << blue_targets.size() << " 个";
            for (const auto& target : red_targets) {
                std::cout << " | red@" << target.box.x << "," << target.box.y
                          << " " << target.box.width << "x" << target.box.height
                          << " area=" << static_cast<int>(target.area);
            }
            for (const auto& target : blue_targets) {
                std::cout << " | blue@" << target.box.x << "," << target.box.y
                          << " " << target.box.width << "x" << target.box.height
                          << " area=" << static_cast<int>(target.area);
            }
            std::cout << "\n";
        }

        // 4.6 写出标注帧
        writer.write(annotated);

        if (frame_index % detection_config::progress_interval == 0) {
            std::cout << "[进度] 第 " << frame_index << " 帧，红框 "
                      << red_targets.size() << " 个，蓝框 " << blue_targets.size() << " 个\n";
        }
        ++frame_index;
    }

    source.release();
    writer.release();
    std::cout << "[信息] 视频读取结束，共处理 " << frame_index << " 帧。\n";

    if (frame_index == 0) {
        std::cerr << "[失败] 未从输入视频中读到任何帧，请检查文件是否损坏。\n";
        return 1;
    }
    if (!mask_saved || !keyframe_saved) {
        std::cerr << "[警告] 部分样图未生成（视频过短或写入失败），请检查输出目录。\n";
    }

    // ---------------- 5. 统计与结果路径 ----------------
    const double mean_red = static_cast<double>(total_red) / static_cast<double>(frame_index);
    const double mean_blue = static_cast<double>(total_blue) / static_cast<double>(frame_index);

    std::cout << "\n================ 处理统计 ================\n"
              << "输入帧数          : " << frame_index << "\n"
              << "红色目标累计框数  : " << total_red << "（平均 " << mean_red << " 个/帧）\n"
              << "蓝色目标累计框数  : " << total_blue << "（平均 " << mean_blue << " 个/帧）\n"
              << "最大红色目标面积  : " << max_red_area << " px^2\n"
              << "最大蓝色目标面积  : " << max_blue_area << " px^2\n"
              << "无目标帧数        : " << frames_without_target << "\n"
              << "面积门限          : " << detection_config::min_area_px << " px^2\n"
              << "输出视频          : " << video_path.string() << "\n"
              << "红色掩码样图      : " << red_mask_path.string() << "\n"
              << "蓝色掩码样图      : " << blue_mask_path.string() << "\n"
              << "关键帧结果图      : " << keyframe_path.string() << "\n"
              << "==========================================\n";
    return 0;
}