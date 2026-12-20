#pragma once

#include "AppState.hpp"

#include <chrono>
#include <opencv2/core.hpp>

// Текстова інформація на кадрі: режим, лічильник кадрів, FPS, середня інтенсивність каналів, довідка.
class InfoOverlay {
public:
    void tick();
    void draw(cv::Mat& frame, const AppState& state) const;

    double fps() const { return fps_; }
    long long frameCount() const { return frames_; }

private:
    long long frames_ = 0;
    double fps_ = 0.0;
    std::chrono::steady_clock::time_point last_ = std::chrono::steady_clock::now();
};

void drawTextBlock(cv::Mat& frame, const std::vector<std::string>& lines, cv::Point origin,
                   double scale = 0.5, const cv::Scalar& color = cv::Scalar(255, 255, 255));
