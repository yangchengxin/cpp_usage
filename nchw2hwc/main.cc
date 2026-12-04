// NCHW -> HWC 变换示例
//
// NCHW：内存布局为 [c][h][w]，每个通道的整张平面连续存放（常见于 PyTorch / 推理框架输出）。
// HWC ：内存布局为 [h][w][c]，同一像素的 C 个通道连续存放（常见于 OpenCV / 图像显示）。
//
// 程序内容：
//   1. 用一组可读的数值演示 NCHW -> HWC 的搬运过程并逐元素校验；
//   2. 再做一次 HWC -> NCHW 的逆变换，验证可以还原；
//   3. 检查非法参数。
//
// 提示：HWC 与 cv::Mat(H, W, CV_32FC(C)) 的内存布局一致，已引入 OpenCV 的工程可以直接
// 用 cv::Mat mat(H, W, CV_32FC(C), dst.data()); 包装输出，无需额外拷贝。
// 本模块本身不依赖 OpenCV，保证在任意 C++ 环境中都能构建。

#include "nchw2hwc.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

namespace {

// 生成便于观察的值：v = h*100 + w*10 + c
float make_value(int h, int w, int c)
{
    return static_cast<float>(h * 100 + w * 10 + c);
}

void print_nchw(const std::vector<float>& data, int C, int H, int W)
{
    std::cout << "NCHW 布局：每个通道是一张 HxW 平面\n";
    for (int c = 0; c < C; ++c) {
        std::cout << "  c=" << c << "\n";
        for (int h = 0; h < H; ++h) {
            std::cout << "    ";
            for (int w = 0; w < W; ++w) {
                std::cout << std::setw(4) << data[c * H * W + h * W + w];
            }
            std::cout << "\n";
        }
    }
}

void print_hwc(const std::vector<float>& data, int C, int H, int W)
{
    std::cout << "HWC 布局：每行一个 h，每列一个 w，方括号内是 C 个通道\n";
    for (int h = 0; h < H; ++h) {
        std::cout << "  h=" << h << " ";
        for (int w = 0; w < W; ++w) {
            std::cout << "[";
            for (int c = 0; c < C; ++c) {
                if (c) std::cout << ", ";
                std::cout << std::setw(3) << data[(h * W + w) * C + c];
            }
            std::cout << "] ";
        }
        std::cout << "\n";
    }
}

// 逐元素与预期布局对照，返回不一致的元素个数
int verify_hwc(const std::vector<float>& src_nchw, const std::vector<float>& dst_hwc,
               int C, int H, int W)
{
    int errors = 0;
    for (int h = 0; h < H; ++h) {
        for (int w = 0; w < W; ++w) {
            for (int c = 0; c < C; ++c) {
                const float expect = make_value(h, w, c);
                const float actual = dst_hwc[(h * W + w) * C + c];
                const float original = src_nchw[c * H * W + h * W + w];
                if (actual != expect || original != expect) {
                    if (++errors <= 5) {
                        std::cout << "  不一致：c=" << c << " h=" << h << " w=" << w
                                  << " 期望 " << expect << "，实际 " << actual << "\n";
                    }
                }
            }
        }
    }
    return errors;
}

void demo_small_case()
{
    const int C = 3, H = 2, W = 3;

    std::vector<float> nchw(static_cast<size_t>(C) * H * W);
    for (int c = 0; c < C; ++c)
        for (int h = 0; h < H; ++h)
            for (int w = 0; w < W; ++w)
                nchw[c * H * W + h * W + w] = make_value(h, w, c);

    print_nchw(nchw, C, H, W);

    // ---- NCHW -> HWC ----
    std::vector<float> hwc(nchw.size(), -1.0f);
    if (!nchw2hwc::nchw_to_hwc(nchw.data(), hwc.data(), C, H, W)) {
        std::cerr << "nchw_to_hwc 参数非法\n";
        return;
    }

    std::cout << "\n-- 执行 nchw_to_hwc --\n";
    print_hwc(hwc, C, H, W);

    const int errors = verify_hwc(nchw, hwc, C, H, W);
    std::cout << "\n校验结果：" << (errors == 0 ? "全部正确" : "存在错误") << "（不一致元素 "
              << errors << " 个）\n";

    // ---- HWC -> NCHW 往返 ----
    std::vector<float> restored(nchw.size(), -1.0f);
    if (!nchw2hwc::hwc_to_nchw(hwc.data(), restored.data(), C, H, W)) {
        std::cerr << "hwc_to_nchw 参数非法\n";
        return;
    }
    std::cout << "往返校验（HWC -> NCHW）："
              << (restored == nchw ? "成功还原" : "还原失败") << "\n";

    // ---- 非法参数 ----
    std::cout << "空指针返回：" << (nchw2hwc::nchw_to_hwc(nullptr, hwc.data(), C, H, W) ? "true"
                                                                                     : "false")
              << "\n";
}

}  // namespace

int main()
{
    std::cout << "========== NCHW -> HWC 功能演示 ==========\n\n";
    demo_small_case();
    return 0;
}