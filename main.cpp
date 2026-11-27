// =============================================================
//  视觉第一次作业：图像目标检测（OpenCV）
//
//  任务一：框出蓝色矩形区域（黄框）与红色矩形区域（绿框）
//  任务二：识别并框选装甲板灯条（附带灯条配对成装甲板）
//
//  运行方式（工作目录为工程根目录）：
//    vision_hw            两个任务都跑
//    vision_hw 1          只跑任务一
//    vision_hw 2          只跑任务二
//    vision_hw all show   跑完弹窗显示结果（按任意键关闭）
// =============================================================

#include <opencv2/opencv.hpp>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {

// 用旋转矩形（minAreaRect）把掩膜里的每一块目标框出来。
// 用旋转矩形而不是 boundingRect，是因为图里有倾斜的条块，
// 正矩形会框出一大圈空白。
void drawRotatedBoxes(cv::Mat& img, const cv::Mat& mask,
                      cv::Scalar color, double minArea)
{
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    int kept = 0;
    for (const auto& c : contours)
    {
        if (cv::contourArea(c) < minArea) continue;   // 面积过滤，去掉噪点

        cv::RotatedRect rr = cv::minAreaRect(c);
        cv::Point2f p[4];
        rr.points(p);                                  // 取四个角点
        for (int i = 0; i < 4; ++i)
            cv::line(img, p[i], p[(i + 1) % 4], color, 2, cv::LINE_AA);
        ++kept;
    }
    std::printf("  boxes kept = %d\n", kept);
}

// ---------------------------------------------------------------
// 任务一：颜色区域检测
// BGR 里颜色和亮度混在一起，光照一变阈值就失效；
// HSV 把色相(H)单独拆出来，只卡 H 就能稳定分离颜色。
// 坑：OpenCV 的 H 范围是 0~180（不是 0~360）；红色跨 0/180 边界，需要两段取并集。
// ---------------------------------------------------------------
void runTask1(const std::string& src, const std::string& dst, bool show)
{
    cv::Mat img = cv::imread(src);
    if (img.empty())
    {
        std::printf("[task1] cannot open '%s'\n", src.c_str());
        return;
    }
    std::printf("[task1] image %dx%d\n", img.cols, img.rows);

    cv::Mat hsv;
    cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);

    // 蓝色：实测 H 在 103~107，留出余量取 95~115
    cv::Mat maskBlue;
    cv::inRange(hsv, cv::Scalar(95, 60, 60), cv::Scalar(115, 255, 255), maskBlue);

    // 红色：H 跨 0，两段分别取再并集
    cv::Mat r1, r2, maskRed;
    cv::inRange(hsv, cv::Scalar(0,   60, 60), cv::Scalar(10,  255, 255), r1);
    cv::inRange(hsv, cv::Scalar(170, 60, 60), cv::Scalar(180, 255, 255), r2);
    cv::bitwise_or(r1, r2, maskRed);

    cv::Mat out = img.clone();
    std::printf("[task1] blue:");
    drawRotatedBoxes(out, maskBlue, cv::Scalar(0, 255, 255), 50);  // 蓝 -> 黄框
    std::printf("[task1] red :");
    drawRotatedBoxes(out, maskRed,  cv::Scalar(0, 255, 0),   50);  // 红 -> 绿框

    cv::imwrite(dst, out);
    std::printf("[task1] saved '%s'\n", dst.c_str());

    if (show)
    {
        cv::namedWindow("task1", cv::WINDOW_NORMAL);
        cv::imshow("task1", out);
        cv::waitKey(0);
    }
}

// ---------------------------------------------------------------
// 任务二：装甲板灯条检测
// 思路：灯条是"又亮又橙"的细长竖直亮条，三个条件一起卡：
//   1) V 很高  —— 图整体很暗（中位亮度 16），只有灯条亮
//   2) H 在橙色段 —— 排除白色的编号、梯子等亮物体
//   3) 长宽比大 —— 灯条细长，排除方形亮斑
// 特别注意：灯条中心过曝成白色，实测 HSV=(42, 5, 254)，饱和度 S 只有 5。
// 所以 S 的阈值不能卡太高，否则灯条会被挖空甚至断开。
// 这里用 RETR_EXTERNAL 只取外轮廓，内部的"白芯空洞"就会被自动忽略。
// ---------------------------------------------------------------
void runTask2(const std::string& src, const std::string& dst, bool show)
{
    cv::Mat img = cv::imread(src);
    if (img.empty())
    {
        std::printf("[task2] cannot open '%s'\n", src.c_str());
        return;
    }
    std::printf("[task2] image %dx%d\n", img.cols, img.rows);

    cv::Mat hsv;
    cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);

    cv::Mat mask;
    cv::inRange(hsv, cv::Scalar(0, 60, 150), cv::Scalar(35, 255, 255), mask);
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE,
                     cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3)));

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<cv::RotatedRect> bars;
    for (const auto& c : contours)
    {
        if (cv::contourArea(c) < 100.0) continue;

        cv::RotatedRect rr = cv::minAreaRect(c);
        float L = std::max(rr.size.width, rr.size.height);   // 长边
        float W = std::min(rr.size.width, rr.size.height);   // 短边
        if (W < 3.0f) continue;

        float aspect = L / W;
        if (aspect < 2.5f || aspect > 12.0f) continue;  // 灯条一定细长
        if (L < 25.0f || L > 120.0f)        continue;   // 长度范围

        bars.push_back(rr);                              // 注意：存原始 rr，别存交换过的 w/h
    }
    std::printf("[task2] light bars = %d\n", (int)bars.size());

    cv::Mat out = img.clone();
    for (const auto& rr : bars)
    {
        cv::Point2f p[4];
        rr.points(p);
        for (int i = 0; i < 4; ++i)
            cv::line(out, p[i], p[(i + 1) % 4], cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
    }

    // 加分项：两条灯条配对成一块装甲板。
    // 判据：左右间距合理、上下几乎等高、长度相近。
    int pairCnt = 0;
    std::vector<bool> used(bars.size(), false);
    for (size_t i = 0; i < bars.size(); ++i)
    {
        if (used[i]) continue;

        int   best   = -1;
        float bestDx = 1e9f;
        for (size_t j = i + 1; j < bars.size(); ++j)
        {
            if (used[j]) continue;

            float dx = std::abs(bars[i].center.x - bars[j].center.x);
            float dy = std::abs(bars[i].center.y - bars[j].center.y);
            float Li = std::max(bars[i].size.width, bars[i].size.height);
            float Lj = std::max(bars[j].size.width, bars[j].size.height);
            float lenDiff = std::abs(Li - Lj) / std::max(Li, Lj);

            if (dx < 20.0f || dx > 450.0f) continue;   // 本图两组间距分别是 145 和 398
            if (dy > 20.0f)                continue;
            if (lenDiff > 0.4f)            continue;

            if (dx < bestDx) { bestDx = dx; best = static_cast<int>(j); }
        }

        if (best >= 0)
        {
            used[i] = used[best] = true;
            ++pairCnt;

            cv::Rect plate = bars[i].boundingRect() | bars[best].boundingRect();
            plate.x      -= 15;
            plate.y      -= 15;
            plate.width  += 30;
            plate.height += 30;
            plate &= cv::Rect(0, 0, out.cols, out.rows);   // 别越界
            cv::rectangle(out, plate, cv::Scalar(255, 0, 255), 2, cv::LINE_AA);
        }
    }
    std::printf("[task2] armor plates paired = %d\n", pairCnt);

    cv::imwrite(dst, out);
    std::printf("[task2] saved '%s'\n", dst.c_str());

    if (show)
    {
        cv::namedWindow("task2", cv::WINDOW_NORMAL);
        cv::imshow("task2", out);
        cv::waitKey(0);
    }
}

}  // namespace

// 图片路径统一基于"源码根目录"，由 CMakeLists.txt 通过编译宏传进来。
// 这样无论从 VS（工作目录是 out/build/x64-Debug）还是命令行运行，都能找到图。
#ifndef PROJECT_SOURCE_DIR
#define PROJECT_SOURCE_DIR "."
#endif

static std::string pathOf(const std::string& relative)
{
    std::string dir = PROJECT_SOURCE_DIR;
    while (!dir.empty() && (dir.back() == '/' || dir.back() == '\\'))
        dir.pop_back();
    return dir + "/" + relative;
}

int main(int argc, char** argv)
{
    std::string which = (argc > 1) ? argv[1] : "all";
    bool show = false;
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "show") show = true;

    std::printf("source dir = %s\n", PROJECT_SOURCE_DIR);

    if (which == "all" || which == "1")
        runTask1(pathOf("images/task1.png.jpg"), pathOf("result_task1.png"), show);

    if (which == "all" || which == "2")
        runTask2(pathOf("images/task2_armor.jpg"), pathOf("result_task2.png"), show);

    return 0;
}
