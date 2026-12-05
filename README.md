# 基于 HSV 色域的红蓝目标视频框选
- 输入：`input/final_assessment_red_blue.mp4`（1920×1080，30.006 FPS，356 帧，约 11.86 s，25.7 MB）

- 输出：**[result/red_blue_annotated.mp4](result/red_blue_annotated.mp4)**
  + 3 张结果样图
- 环境：Ubuntu 22.04 LTS + OpenCV 4.5.4 + CMake 3.22 + g++ 11（C++17）

![第 338 帧标注结果](result/keyframe_result.jpg)

<p align="center">第 338 帧：红框套红色方块，蓝框套蓝色方块，掩码与框逐帧重算</p>

## 一、目录结构

```
付茂修_红蓝视频框选/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── input/
│   └── final_assessment_red_blue.mp4     # 考核视频（只读输入，未纳入仓库，需自行放入）
├── src/
│   ├── main.cpp                          # 入口：参数解析、逐帧流程、统计与错误提示
│   ├── config/
│   │   └── detection_config.h            # 全部可调参数（HSV、面积门限、形态学、绘制）
│   ├── model/
│   │   ├── color_range.h                 # ColorRange / ColorConfig 数据结构
│   │   └── color_range.cpp               # 由配置生成红（双区间）+ 蓝的完整配置
│   ├── device/
│   │   ├── video_source.h                # 视频输入接口
│   │   └── video_source.cpp              # VideoCapture 封装、方向校正、帧率兜底
│   ├── algorithm/
│   │   ├── color_segment.h/.cpp          # BGR→HSV、inRange、红色双区间 OR、形态学去噪
│   │   └── contour_filter.h/.cpp         # findContours、contourArea 过滤、boundingRect、绘制
│   └── tool/
│       └── output_writer.h/.cpp          # VideoWriter、imwrite 与写失败处理
└── result/
    ├── red_blue_annotated.mp4            # 完整标注视频（356 帧）
    ├── red_mask_sample.png               # 第 338 帧红色掩码
    ├── blue_mask_sample.png              # 第 338 帧蓝色掩码
    └── keyframe_result.jpg               # 第 338 帧标注结果图
```

**main 只做编排，device 只管输入，model 只存配置，algorithm 只做计算，tool 只管输出**。

## 二、编译与运行

```bash
# 依赖（Ubuntu 22.04）
sudo apt update && sudo apt install -y build-essential cmake libopencv-dev

# 编译
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel "$(nproc)"

# 运行：第一个参数是输入视频，第二个参数是输出目录（相对路径，可在任意目录复现）
./build/color_mask_demo input/final_assessment_red_blue.mp4 result
```
## 三、处理流程

| 步骤 | 实现位置 | 关键调用 |
|---|---|---|
| 1 打开并逐帧读取 | `device/video_source.cpp` | `cv::VideoCapture`（优先 `CAP_FFMPEG`）、`read()` |
| 2 BGR → HSV | `algorithm/color_segment.cpp` | `cv::cvtColor(frame, hsv, COLOR_BGR2HSV)` |
| 3 红色、蓝色掩码 | 同上 | `cv::inRange(hsv, lower, upper, mask)` |
| 4 红色双区间合并 | 同上 | 两次 `inRange` + `cv::bitwise_or` |
| 5 轮廓提取 | `algorithm/contour_filter.cpp` | `cv::findContours(..., RETR_EXTERNAL, CHAIN_APPROX_SIMPLE)` |
| 6 面积过滤 | 同上 | `cv::contourArea`，与 `min_area_px` 比较 |
| 7 外接矩形与绘制 | 同上 | `cv::boundingRect`、`cv::rectangle`、`cv::putText` |
| 8 写出标注视频 | `tool/output_writer.cpp` | `cv::VideoWriter`（`mp4v`，帧率/尺寸取输入值） |

数据流：`字符串路径 → cv::Mat(BGR) → cv::Mat(HSV) → 两张 0/255 掩码 → 轮廓 → 面积过滤 → 外接矩形 → 标注帧 → mp4`。

## 四、参数与调节依据

### 1. HSV 阈值（`src/config/detection_config.h`）

| 目标 | 下界 (H,S,V) | 上界 (H,S,V) | 说明 |
|---|---|---|---|
| 红色低端 | (0, 110, 50) | (10, 255, 255) | 红色跨 0 点，必须拆两段 |
| 红色高端 | (168, 110, 50) | (179, 255, 255) | 本片红色方块主峰在 H≈174~179 |
| 蓝色 | (100, 120, 45) | (135, 255, 255) | 蓝色方块 H≈113~119，留足余量 |

调节依据：

1. 对 5%、25%、50%、75%、95% 五个位置取样，统计 `S>120` 像素的色相直方图。
   红色只出现在 H≈0~3 与 H≈170~179 两端，蓝色集中在 H≈113~119，木地板 H≈16~23，绿色地胶 H≈60~90。
   因此红色必须双区间，蓝色用 100~135 单区间即可覆盖。
2. S 下限是抗干扰的关键。背景中蓝色塑料椅、暗部反光在 H≈93~107、S≈60~120，
   把 S 下限从 80 提到 120 后，这类背景噪声整片消失，而目标面仍完整。
3. V 下限设为 45~50：低于此值的阴影区域颜色已不可靠，交给形态学闭运算补洞更稳。

### 2. 面积门限

- `min_area_px = 3000`（约 1920×1080 画面的 0.14%）。
  实测有效目标最小约 4000 px²（出现在方块只剩一角在画面内时），而噪声碎片普遍 < 2000 px²，
  3000 同时满足「不丢边缘目标」与「滤掉反光碎片」。
- `max_area_ratio = 0.50`：超过半屏的连通区域必然是背景误判，直接丢弃。

### 3. 形态学

- 开运算 5×5：去掉孤立的白色噪点，避免它们参与轮廓统计。
- 闭运算 15×15：方块表面有白色贴纸图案与高光，红/蓝掩码会被切成碎片；
  闭运算把同一方块重新连成一个连通域，使外接矩形完整包住方块。

### 4. 其他

- 绘制：红框 `BGR(0,0,255)`、蓝框 `BGR(255,0,0)`，线宽 4；标签文字加深色底板，浅色木纹上也清晰。
- 方向校正：手机视频容器写入了 180° 旋转元数据。程序在 `VideoSource::open` 中读取
  `CAP_PROP_ORIENTATION_META`，若后端未自动应用（`CAP_PROP_ORIENTATION_AUTO=0`）则自行补转，
  保证不同 OpenCV 版本得到同一观看方向，且输出尺寸仍为 1920×1080。

## 五、运行结果

终端输出（节选）：

```
[信息] 输入视频: input/final_assessment_red_blue.mp4
[信息] 分辨率: 1920x1080，帧率: 30.0061，总帧数: 356
[进度] 第 0 帧，红框 2 个，蓝框 1 个
[抽查] 第 18 帧: 红框 2 个, 蓝框 1 个 | red@586,350 555x643 area=236102 | ...
[抽查] 第 89 帧: 红框 2 个, 蓝框 4 个 | red@641,566 687x514 area=240733 | ...
[抽查] 第 178 帧: 红框 1 个, 蓝框 1 个 | red@754,354 641x726 area=251457 | blue@858,0 614x318 area=123114
[抽查] 第 267 帧: 红框 1 个, 蓝框 1 个 | red@495,440 423x380 area=119127 | blue@1081,562 357x386 area=95430
[抽查] 第 338 帧: 红框 2 个, 蓝框 1 个 | red@434,269 384x411 area=111394 | ...
[信息] 视频读取结束，共处理 356 帧。
输入帧数          : 356
红色目标累计框数  : 563（平均 1.58 个/帧）
蓝色目标累计框数  : 568（平均 1.60 个/帧）
最大红色目标面积  : 492501 px^2
最大蓝色目标面积  : 202468 px^2
无目标帧数        : 0
```

结果文件（均已提交到本仓库，点击文件名即可在 GitHub 上直接查看或播放）：

| 文件 | 内容 |
|---|---|
| [result/red_blue_annotated.mp4](result/red_blue_annotated.mp4) | 356 帧全部标注，30.006 FPS、1920×1080，时长与输入一致（约 11.86 s），25.3 MB |
| [result/red_mask_sample.png](result/red_mask_sample.png) | 第 338 帧红色掩码（低端 + 高端 OR 并做形态学去噪） |
| [result/blue_mask_sample.png](result/blue_mask_sample.png) | 第 338 帧蓝色掩码 |
| [result/keyframe_result.jpg](result/keyframe_result.jpg) | 第 338 帧标注结果图，红蓝方块同时完整入画 |

三张样图统一取第 338 帧（时间轴 95%），是为了让「原图 / 红掩码 / 蓝掩码 / 标注图」四者逐像素对应，其余抽查点（5%、25%、50%、75%）的统计已打印在终端。

## 六、效果分析

1. **类别不混淆**：红框只来自红色掩码、蓝框只来自蓝色掩码，两条链路互不共用，
   视频中未出现红框套蓝块或蓝框套红块的情况。
2. **移动与旋转可跟随**：方块在 11.86 s 内被反复翻转、抛起，外接矩形逐帧重算，
   没有出现框「拖影」或丢失，单帧最坏情况也只是方块只余一角在画面内时框被画面边缘截断。
3. **背景误框很少**：木地板（H≈16~23）、绿色地胶（H≈60~90）、白色标线与金属支架都没有产生误框；
   提高 S 下限后，暗部反光碎片已完全消失。唯一的干扰来自同色物体（见下方问题一）。
4. **已知问题一：同色物体误检**。镜头扫过右侧背景时，蓝色椅面与蓝色塑料板会被检出小蓝框
   （如第 89~114 帧、第 190~198 帧）。它们同样满足「蓝色 + 高饱和」，仅靠 HSV 无法与方块区分；
   但框的颜色与对象颜色仍然一致，属于同色物体误检，不是红蓝类别混淆。
5. **已知问题二：视场外无目标**。第 137~158 帧镜头转向地面，蓝方块完全离开画面，
   这段共 22 帧没有蓝框，属于正确结果而非漏检；程序对这类帧只给出提示，不会伪造框。
6. **已知问题三：快速翻转的运动模糊**。方块被抛起时边缘明显拖影，掩码边缘会向内收缩几个像素，
   外接矩形偶尔比实物略小，但不影响类别判定。

## 七、可扩展改进

1. **抑制同色背景**：对本固定机位场景加 ROI（只处理台阶以上区域），或对掩码做连通域面积上限 +
   位置先验，可去掉蓝色塑料椅这类误检。
2. **抗遮挡与粘连**：位置相邻的红蓝方块在掩码层面不会粘连（颜色不同），
   但两个同色方块贴近时会被闭运算连成一块，可用 `minAreaRect` 或分水岭/距离变换拆分。
3. **时序稳定**：对每帧框做简易跟踪，可进一步减少抖动与瞬时漏检。
4. **自适应阈值**：统计每帧目标区域的平均 S/V，按光照整体漂移小幅调整 V 下限，
   比固定阈值更适合室内灯光变化。
5. **光照与阴影**：阴影面 V 过低会导致掩码缺口，改进方向是先做直方图均衡或 gamma 校正，
   再进入 HSV 阈值，比单纯降低 V 下限更稳。
