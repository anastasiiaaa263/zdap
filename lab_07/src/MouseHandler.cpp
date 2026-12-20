#include "MouseHandler.hpp"

#include <opencv2/highgui.hpp>

#include <algorithm>

MouseHandler::MouseHandler(AppState& state, const std::string& windowName) : state_(state) {
    cv::setMouseCallback(windowName, &MouseHandler::onMouse, this);
}

void MouseHandler::setFrameSize(int width, int height) {
    width_ = width;
    height_ = height;
}

void MouseHandler::onMouse(int event, int x, int y, int flags, void* userdata) {
    static_cast<MouseHandler*>(userdata)->handle(event, x, y, flags);
}

void MouseHandler::handle(int event, int x, int y, int flags) {
    const cv::Point p(x, y);
    switch (event) {
        case cv::EVENT_LBUTTONDOWN:
            state_.drawing = true;
            state_.currentShape = {state_.drawTool, p, p};
            break;
        case cv::EVENT_MOUSEMOVE:
            if (state_.drawing) state_.currentShape.to = p;
            break;
        case cv::EVENT_LBUTTONUP:
            if (state_.drawing) {
                state_.currentShape.to = p;
                state_.shapes.push_back(state_.currentShape);
                state_.drawing = false;
            }
            break;
        case cv::EVENT_RBUTTONDOWN:
            state_.showPicture = true;
            state_.picturePos = {static_cast<double>(x) / width_, static_cast<double>(y) / height_};
            break;
        case cv::EVENT_MOUSEWHEEL: {
            const int delta = cv::getMouseWheelDelta(flags);
            state_.zoom = std::clamp(state_.zoom * (delta > 0 ? 1.1 : 1 / 1.1), 1.0, 8.0);
            state_.zoomCenter = {static_cast<double>(x) / width_, static_cast<double>(y) / height_};
            break;
        }
        default:
            break;
    }
}
