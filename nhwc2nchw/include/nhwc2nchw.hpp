#ifndef CPP_USAGE_NHWC2NCHW_HPP
#define CPP_USAGE_NHWC2NCHW_HPP

namespace nhwc2nchw {

// NHWC -> NCHW 变换（单样本，不含 batch 维）
// src 内存布局：src[(h * W + w) * C + c]
// dst 内存布局：dst[c * H * W + h * W + w]
// 参数非法（空指针 / 维度非正）时返回 false，不写 dst。
bool nhwc_to_nchw(const float* src, float* dst, int C, int H, int W);

// NCHW -> NHWC 变换（nhwc_to_nchw 的逆向变换）
bool nchw_to_nhwc(const float* src, float* dst, int C, int H, int W);

}  // namespace nhwc2nchw

#endif  // CPP_USAGE_NHWC2NCHW_HPP