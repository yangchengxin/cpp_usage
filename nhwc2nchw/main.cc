// NHWC <-> NCHW 变换示例
//
// NHWC：内存布局为 [h][w][c]，同一像素的 C 个通道连续存放（常见于 TensorFlow / 相机数据）。
// NCHW：内存布局为 [c][h][w]，每个通道的整张平面连续存放（常见于 PyTorch / OpenCV DNN 等）。
//
// 程序内容：
//   1. 用一组可读的数值演示 NHWC -> NCHW 的搬运过程并逐元素校验；
//   2. 再做一次 NCHW -> NHWC 的逆变换，验证可以还原；
//   3. 简单对比两种循环顺序的耗时（连续写 vs 连续读）。

#include "nhwc2nchw.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

// 生成便于观察的值：v = h*100 + w*10 + c
float make_value(int h, int w, int c)
{
    return static_cast<float>(h * 100 + w * 10 + c);
}

void print_nhwc(const std::vector<float>& data, int C, int H, int W)
{
    std::cout << "NHWC 布局：每行一个 h，每列一个 w，方括号内是 C 个通道\n";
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

// 逐元素与预期布局对照，返回不一致的元素个数
int verify_nchw(const std::vector<float>& src_nhwc, const std::vector<float>& dst_nchw,
                int C, int H, int W)
{
    int errors = 0;
    for (int c = 0; c < C; ++c) {
        for (int h = 0; h < H; ++h) {
            for (int w = 0; w < W; ++w) {
                const float expect = make_value(h, w, c);
                const float actual = dst_nchw[c * H * W + h * W + w];
                const float original = src_nhwc[(h * W + w) * C + c];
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

    std::vector<float> nhwc(static_cast<size_t>(H) * W * C);
    for (int h = 0; h < H; ++h)
        for (int w = 0; w < W; ++w)
            for (int c = 0; c < C; ++c)
                nhwc[(h * W + w) * C + c] = make_value(h, w, c);

    print_nhwc(nhwc, C, H, W);

    // ---- NHWC -> NCHW ----
    std::vector<float> nchw(nhwc.size(), -1.0f);
    if (!nhwc2nchw::nhwc_to_nchw(nhwc.data(), nchw.data(), C, H, W)) {
        std::cerr << "nhwc_to_nchw 参数非法\n";
        return;
    }

    std::cout << "\n-- 执行 nhwc_to_nchw --\n";
    print_nchw(nchw, C, H, W);

    const int errors = verify_nchw(nhwc, nchw, C, H, W);
    std::cout << "\n校验结果：" << (errors == 0 ? "全部正确" : "存在错误") << "（不一致元素 "
              << errors << " 个）\n";

    // ---- NCHW -> NHWC 往返 ----
    std::vector<float> restored(nhwc.size(), -1.0f);
    if (!nhwc2nchw::nchw_to_nhwc(nchw.data(), restored.data(), C, H, W)) {
        std::cerr << "nchw_to_nhwc 参数非法\n";
        return;
    }
    std::cout << "往返校验（NCHW -> NHWC）："
              << (restored == nhwc ? "成功还原" : "还原失败") << "\n";

    // ---- 非法参数 ----
    std::cout << "空指针返回：" << (nhwc2nchw::nhwc_to_nchw(nullptr, nchw.data(), C, H, W) ? "true"
                                                                                     : "false")
              << "\n";
}

// 对照用：外层按通道遍历，dst 连续写、src 跨步读
bool nhwc_to_nchw_channel_outer(const float* src, float* dst, int C, int H, int W)
{
    const int HW = H * W;
    for (int c = 0; c < C; ++c) {
        const float* src_c = src + c;
        float* dst_c = dst + static_cast<long long>(c) * HW;
        for (int i = 0; i < HW; ++i) {
            dst_c[i] = src_c[i * C];
        }
    }
    return true;
}

double benchmark(bool (*fn)(const float*, float*, int, int, int),
                 const float* src, float* dst, int C, int H, int W, int iters)
{
    // 预热
    (void)fn(src, dst, C, H, W);

    const auto begin = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iters; ++i) {
        (void)fn(src, dst, C, H, W);
    }
    const auto end = std::chrono::high_resolution_clock::now();

    const double total_ms =
        std::chrono::duration<double, std::milli>(end - begin).count();
    return total_ms / iters;
}

void run_benchmark_case(int C, int H, int W, int iters)
{
    std::vector<float> src(static_cast<size_t>(C) * H * W);
    for (size_t i = 0; i < src.size(); ++i)
        src[i] = static_cast<float>(i & 0x3ff);

    std::vector<float> dst(src.size());
    std::vector<float> golden(src.size());

    nhwc2nchw::nhwc_to_nchw(src.data(), golden.data(), C, H, W);

    const double t_lib = benchmark(nhwc2nchw::nhwc_to_nchw, src.data(), dst.data(), C, H, W, iters);
    const bool same = dst == golden;

    const double t_alt =
        benchmark(nhwc_to_nchw_channel_outer, src.data(), dst.data(), C, H, W, iters);

    const double min_t = std::min(t_lib, t_alt);
    const double max_t = std::max(t_lib, t_alt);
    const bool comparable = (max_t - min_t) < 0.02 * max_t;  // 差距小于 2% 视为相当

    std::cout << "\n-- 性能对比（C=" << C << " H=" << H << " W=" << W << "，平均 "
              << iters << " 次）--\n"
              << "  nhwc_to_nchw（src 连续读）：  " << std::fixed << std::setprecision(3) << t_lib
              << " ms\n"
              << "  按通道外层（dst 连续写）：    " << t_alt << " ms\n"
              << "  更快的是："
              << (comparable ? "两者相当"
                             : (t_lib < t_alt ? "src 连续读（库实现）" : "dst 连续写（对照实现）"))
              << "\n"
              << "  两种实现结果一致：" << (same ? "是" : "否") << "\n";
}

void demo_benchmark()
{
    run_benchmark_case(3, 512, 512, 20);   // 常见图像通道数
    run_benchmark_case(64, 256, 256, 20);  // 多通道特征图
}

}  // namespace

int main()
{
    std::cout << "========== NHWC -> NCHW 功能演示 ==========\n\n";
    demo_small_case();
    demo_benchmark();
    return 0;
}