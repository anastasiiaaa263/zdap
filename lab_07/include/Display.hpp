#pragma once

#include "AppState.hpp"

#include <opencv2/core.hpp>
#include <string>

// Вікно відображення результату та слайдери (trackbar) для яскравості та розмиття.
class Display {
public:
    explicit Display(const std::string& windowName);
    ~Display();

    const std::string& name() const { return name_; }
    void readControls(AppState& state) const;
    void show(const cv::Mat& frame) const;
    bool isOpen() const;

private:
    std::string name_;
};
