#include "model/color_range.h"

#include "config/detection_config.h"

namespace model {

namespace dc = detection_config;

ColorConfig makeColorConfig()
{
    ColorConfig config;

    // 红框：BGR = (0, 0, 255)
    config.red_low = {"red", dc::red_low_min, dc::red_low_max, cv::Scalar(0, 0, 255)};
    config.red_high = {"red", dc::red_high_min, dc::red_high_max, cv::Scalar(0, 0, 255)};

    // 蓝框：BGR = (255, 0, 0)
    config.blue = {"blue", dc::blue_min, dc::blue_max, cv::Scalar(255, 0, 0)};

    return config;
}

}  // namespace model