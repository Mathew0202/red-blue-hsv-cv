// 全部可调参数集中在本文件：改参数不改流程。
// HSV 说明：8 位图像下 H ∈ [0, 179]，S、V ∈ [0, 255]。
#pragma once

#include <array>

#include <opencv2/core.hpp>

namespace detection_config {

// ---------------- 一、颜色阈值（红色双区间 + 蓝色单区间）----------------
// 红色跨越色相环的 0 点，必须拆成低端 [0, 10] 与高端 [168, 179] 两段，
// 再用 bitwise_or 合并成一张 mask。
inline const cv::Scalar red_low_min(0, 110, 50);
inline const cv::Scalar red_low_max(10, 255, 255);
inline const cv::Scalar red_high_min(168, 110, 50);
inline const cv::Scalar red_high_max(179, 255, 255);

// 蓝色方块在 HSV 中稳定落在 H≈113~119，留出余量取 [100, 135]。
inline const cv::Scalar blue_min(100, 120, 45);
inline const cv::Scalar blue_max(135, 255, 255);

// ---------------- 二、面积门限（噪声过滤）----------------
// 1920×1080 画面约 207 万像素；实测最小有效目标约 4000 px²，
// 木质背景反光碎片普遍 < 2000 px²，故下限定为 3000 px²（约画面 0.14%）。
inline constexpr double min_area_px = 3000.0;
// 上限按画面比例给出，防止整片背景被误判为大目标（本片实际未触发）。
inline constexpr double max_area_ratio = 0.50;

// ---------------- 三、形态学去噪 ----------------
// 开运算去掉白点噪声，闭运算把白贴纸/高光切碎的同一方块重新连通。
inline constexpr int open_ksize = 5;
inline constexpr int close_ksize = 15;

// ---------------- 四、绘制样式 ----------------
inline constexpr int box_thickness = 4;
inline constexpr double label_font_scale = 0.9;
inline constexpr int label_thickness = 2;

// ---------------- 五、抽样与统计 ----------------
// 按时间比例抽查的关键帧位置（5% / 25% / 50% / 75% / 95%）。
inline const std::array<double, 5> sample_ratios{0.05, 0.25, 0.50, 0.75, 0.95};
// 三张样图（红掩码、蓝掩码、结果图）统一取自同一帧，便于互相对照。
// 95% 处（第 338 帧）红蓝方块同时完整入画，是最具说服力的对照帧。
inline constexpr double sample_frame_ratio = 0.95;
// 终端进度打印间隔（帧）。
inline constexpr int progress_interval = 30;

}  // namespace detection_config