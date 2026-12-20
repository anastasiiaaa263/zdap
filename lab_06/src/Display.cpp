#include "Display.hpp"

#include <opencv2/highgui.hpp>

namespace {
const char* kBrightness = "Brightness";
const char* kBlur = "Blur kernel";
}  // namespace

Display::Display(const std::string& windowName) : name_(windowName) {
    // GUI_NORMAL: без панелі інструментів Qt та контекстного меню, щоб ПКМ і колесо працювали в програмі.
    cv::namedWindow(name_, cv::WINDOW_AUTOSIZE | cv::WINDOW_GUI_NORMAL);
    cv::createTrackbar(kBrightness, name_, nullptr, 200);
    cv::setTrackbarPos(kBrightness, name_, 100);
    cv::createTrackbar(kBlur, name_, nullptr, 31);
    cv::setTrackbarMin(kBlur, name_, 1);
    cv::setTrackbarPos(kBlur, name_, 7);
}

Display::~Display() { cv::destroyWindow(name_); }

void Display::readControls(AppState& state) const {
    state.brightness = cv::getTrackbarPos(kBrightness, name_) - 100;
    state.blurKernel = cv::getTrackbarPos(kBlur, name_) | 1;
}

void Display::show(const cv::Mat& frame) const { cv::imshow(name_, frame); }

bool Display::isOpen() const { return cv::getWindowProperty(name_, cv::WND_PROP_VISIBLE) >= 1; }
