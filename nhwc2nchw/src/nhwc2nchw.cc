#include "nhwc2nchw.hpp"

namespace nhwc2nchw {

bool nhwc_to_nchw(const float* src, float* dst, int C, int H, int W)
{
    if (src == nullptr || dst == nullptr || C <= 0 || H <= 0 || W <= 0)
        return false;

    const int HW = H * W;

    // 按像素遍历：src（NHWC 侧）连续读取，dst 分通道跨步写入。
    // 另一种遍历顺序（外层按通道、dst 连续写）见 demo 中的性能对比，
    // 两种顺序在不同通道数下各有优势，可按实际硬件选择。
    for (int h = 0; h < H; ++h) {
        for (int w = 0; w < W; ++w) {
            const float* pixel = src + (h * W + w) * C;
            const int offset = h * W + w;
            for (int c = 0; c < C; ++c) {
                dst[static_cast<long long>(c) * HW + offset] = pixel[c];
            }
        }
    }
    return true;
}

bool nchw_to_nhwc(const float* src, float* dst, int C, int H, int W)
{
    if (src == nullptr || dst == nullptr || C <= 0 || H <= 0 || W <= 0)
        return false;

    const int HW = H * W;

    // 与 nhwc_to_nchw 对称：NHWC 侧（此处为 dst）连续写入，NCHW 侧分通道跨步读取。
    for (int h = 0; h < H; ++h) {
        for (int w = 0; w < W; ++w) {
            float* pixel = dst + (h * W + w) * C;
            const int offset = h * W + w;
            for (int c = 0; c < C; ++c) {
                pixel[c] = src[static_cast<long long>(c) * HW + offset];
            }
        }
    }
    return true;
}

}  // namespace nhwc2nchw