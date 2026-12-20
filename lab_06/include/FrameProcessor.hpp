#pragma once

#include "AppState.hpp"

#include <opencv2/core.hpp>
#include <string>

// Обробка кадру відповідно до поточного режиму та стану програми.
class FrameProcessor {
public:
    explicit FrameProcessor(const std::string& picturePath);

    cv::Mat process(const cv::Mat& frame, AppState& state);

private:
    cv::Mat applyTransforms(const cv::Mat& frame, AppState& state) const;
    cv::Mat applyMode(const cv::Mat& frame, const AppState& state);
    void drawShapes(cv::Mat& frame, const AppState& state) const;
    void drawCrosshair(cv::Mat& frame, const AppState& state) const;
    void drawPicture(cv::Mat& frame, const AppState& state) const;

    static cv::Mat glitch(const cv::Mat& frame, long long tick);
    static cv::Mat cartoon(const cv::Mat& frame);

    cv::Mat picture_;  // BGRA зображення для режиму «картинка в картинці»
    long long tick_ = 0;
};
