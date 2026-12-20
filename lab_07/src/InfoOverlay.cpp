#include "InfoOverlay.hpp"
#include "KeyProcessor.hpp"

#include <opencv2/imgproc.hpp>

#include <iomanip>
#include <sstream>

void drawTextBlock(cv::Mat& frame, const std::vector<std::string>& lines, cv::Point origin, double scale,
                   const cv::Scalar& color) {
    const int font = cv::FONT_HERSHEY_SIMPLEX;
    const int lineH = static_cast<int>(28 * scale) + 6;
    int maxW = 0;
    for (const auto& l : lines) {
        int base = 0;
        maxW = std::max(maxW, cv::getTextSize(l, font, scale, 1, &base).width);
    }
    cv::Rect bg(origin.x - 6, origin.y - lineH, maxW + 12, lineH * static_cast<int>(lines.size()) + 8);
    bg &= cv::Rect(0, 0, frame.cols, frame.rows);
    cv::Mat roi = frame(bg);
    cv::Mat dark(roi.size(), roi.type(), cv::Scalar(0, 0, 0));
    cv::addWeighted(roi, 0.45, dark, 0.55, 0, roi);
    for (size_t i = 0; i < lines.size(); ++i) {
        cv::putText(frame, lines[i], {origin.x, origin.y + static_cast<int>(i) * lineH}, font, scale, color, 1,
                    cv::LINE_AA);
    }
}

void InfoOverlay::tick() {
    ++frames_;
    ++windowFrames_;
    // FPS = кількість кадрів за останні ~0.5 с: коректно і при 200 FPS, і при 2 FPS.
    const auto now = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(now - windowStart_).count();
    if (elapsed >= 0.5) {
        fps_ = windowFrames_ / elapsed;
        windowFrames_ = 0;
        windowStart_ = now;
    }
}

void InfoOverlay::draw(cv::Mat& frame, const AppState& state) const {
    if (state.showHelp) {
        std::vector<std::string> lines;
        std::istringstream ss(KeyProcessor::helpText());
        for (std::string l; std::getline(ss, l);) lines.push_back(l);
        drawTextBlock(frame, lines, {16, 40}, 0.5, cv::Scalar(180, 255, 255));
        return;
    }
    if (!state.showInfo) return;

    const cv::Scalar mean = cv::mean(frame);
    std::ostringstream fps, rgb, misc;
    fps << std::fixed << std::setprecision(1) << "FPS: " << fps_ << "   Frame: " << frames_;
    rgb << std::fixed << std::setprecision(1) << "Mean R/G/B: " << mean[2] << " / " << mean[1] << " / " << mean[0];
    misc << std::fixed << std::setprecision(1) << "Zoom x" << state.zoom << "  Angle " << state.angle
         << "  Bright " << state.brightness;
    const std::vector<std::string> lines = {
        "Mode: " + modeName(state.mode), fps.str(), rgb.str(), misc.str(),
        std::string("Draw: ") + (state.drawTool == DrawTool::Rectangle ? "rectangle" : "line") +
            "   Arrows: " + (state.arrowMode == ArrowMode::Crosshair ? "crosshair" : "rotate/zoom"),
        "Press ? for help"};
    std::vector<std::string> all = lines;
    if (state.faceDetection) {
        std::ostringstream face, det;
        face << "Faces: " << state.faceCount << "   Detector: "
             << (state.threadedDetection ? "background thread" : "main thread")
             << (state.heavyLoad ? " +500ms load" : "");
        det << std::fixed << std::setprecision(1) << "Inference: " << state.inferenceMs
            << " ms   Detections/s: " << state.detectorFps;
        all.insert(all.end() - 1, {face.str(), det.str()});
    }
    drawTextBlock(frame, all, {14, 26}, 0.5);
}
