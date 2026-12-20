#pragma once

#include "AppState.hpp"

#include <opencv2/core.hpp>
#include <string>

// Обробка кадру відповідно до поточного режиму та стану програми.
class FrameProcessor {
public:
    explicit FrameProcessor(const std::string& picturePath);

    // Геометричні перетворення та яскравість (кадр, на якому шукаються обличчя).
    cv::Mat prepare(const cv::Mat& frame, AppState& state);
    // Фільтр режиму, картинка в картинці, фігури та хрестик.
    cv::Mat finish(const cv::Mat& prepared, const AppState& state);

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
