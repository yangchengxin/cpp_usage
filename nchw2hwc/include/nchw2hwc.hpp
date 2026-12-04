#ifndef CPP_USAGE_NCHW2HWC_HPP
#define CPP_USAGE_NCHW2HWC_HPP

namespace nchw2hwc {

// NCHW -> HWC 变换（单样本，不含 batch 维）
// src 内存布局：src[c * H * W + h * W + w]
// dst 内存布局：dst[(h * W + w) * C + c]
// 参数非法（空指针 / 维度非正）时返回 false，不写 dst。
//
// 说明：HWC 是通道交织布局，与 cv::Mat(H, W, CV_32FC(C)) 的内存布局一致。
// 在已引入 OpenCV 的工程中可以把 dst 直接包装成 cv::Mat 使用，例如：
//     cv::Mat mat(H, W, CV_32FC(C), dst.data());
bool nchw_to_hwc(const float* src, float* dst, int C, int H, int W);

// HWC -> NCHW 变换（nchw_to_hwc 的逆向变换）
bool hwc_to_nchw(const float* src, float* dst, int C, int H, int W);

}  // namespace nchw2hwc

#endif  // CPP_USAGE_NCHW2HWC_HPP