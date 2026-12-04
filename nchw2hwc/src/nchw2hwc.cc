#include "nchw2hwc.hpp"

namespace nchw2hwc {

bool nchw_to_hwc(const float* src, float* dst, int C, int H, int W)
{
    if (src == nullptr || dst == nullptr || C <= 0 || H <= 0 || W <= 0)
        return false;

    const int HW = H * W;

    // 按像素遍历：dst（HWC 侧）连续写入，src 分通道跨步读取。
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

bool hwc_to_nchw(const float* src, float* dst, int C, int H, int W)
{
    if (src == nullptr || dst == nullptr || C <= 0 || H <= 0 || W <= 0)
        return false;

    const int HW = H * W;

    // 与 nchw_to_hwc 对称：HWC 侧（此处为 src）连续读取，NCHW 侧分通道跨步写入。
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

}  // namespace nchw2hwc