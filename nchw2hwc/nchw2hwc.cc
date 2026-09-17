#include <opencv2/opencv.hpp>
#include <iostream>

cv::Mat nchw_to_hwc(const float* src, int C, int H, int W)
{
    cv::Mat dst(H, W, CV_32FC(C));  // HWC

    for (int c = 0; c < C; ++c) {
        for (int h = 0; h < H; ++h) {
            for (int w = 0; w < W; ++w) {
                float value = src[c * H * W + h * W + w];
                dst.at<cv::Vec<float, -1>>(h, w)[c] = value;
            }
        }
    }
    return dst;
}

// examples
float* output = nn_ptr->getOutputPtrByIndex(0);
cv::Mat OutputMat = nchw_to_hwc(output, c, h, w);