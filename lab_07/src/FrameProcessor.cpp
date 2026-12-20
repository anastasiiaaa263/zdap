#include "FrameProcessor.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

FrameProcessor::FrameProcessor(const std::string& picturePath) {
    picture_ = cv::imread(picturePath, cv::IMREAD_UNCHANGED);
    if (picture_.empty()) {
        std::cerr << "Warning: picture " << picturePath << " not found, picture-in-picture disabled\n";
    } else if (picture_.channels() == 3) {
        cv::cvtColor(picture_, picture_, cv::COLOR_BGR2BGRA);
    }
}

cv::Mat FrameProcessor::prepare(const cv::Mat& frame, AppState& state) {
    ++tick_;
    cv::Mat out = applyTransforms(frame, state);
    if (state.brightness != 0) {
        out.convertTo(out, -1, 1.0, state.brightness);
    }
    return out;
}

cv::Mat FrameProcessor::finish(const cv::Mat& prepared, const AppState& state) {
    cv::Mat out = applyMode(prepared, state);
    if (out.data == prepared.data) out = out.clone();
    drawPicture(out, state);
    drawShapes(out, state);
    drawCrosshair(out, state);
    return out;
}

cv::Mat FrameProcessor::applyTransforms(const cv::Mat& frame, AppState& state) const {
    cv::Mat out;
    if (state.flipHorizontal && state.flipVertical) {
        cv::flip(frame, out, -1);
    } else if (state.flipHorizontal) {
        cv::flip(frame, out, 1);
    } else if (state.flipVertical) {
        cv::flip(frame, out, 0);
    } else {
        out = frame.clone();
    }

    // Плавне обертання: кут змінюється на rotationSpeed кожен кадр.
    state.angle = std::fmod(state.angle + state.rotationSpeed, 360.0);
    if (std::abs(state.angle) > 1e-6) {
        const cv::Point2f center(out.cols / 2.0f, out.rows / 2.0f);
        const cv::Mat rot = cv::getRotationMatrix2D(center, state.angle, 1.0);
        cv::warpAffine(out, out, rot, out.size());
    }

    if (state.zoom > 1.0 + 1e-6) {
        const int w = static_cast<int>(out.cols / state.zoom);
        const int h = static_cast<int>(out.rows / state.zoom);
        int x = static_cast<int>(state.zoomCenter.x * out.cols) - w / 2;
        int y = static_cast<int>(state.zoomCenter.y * out.rows) - h / 2;
        x = std::clamp(x, 0, out.cols - w);
        y = std::clamp(y, 0, out.rows - h);
        cv::resize(out(cv::Rect(x, y, w, h)), out, frame.size(), 0, 0, cv::INTER_LINEAR);
    }
    return out;
}

cv::Mat FrameProcessor::applyMode(const cv::Mat& frame, const AppState& state) {
    cv::Mat out, gray;
    switch (state.mode) {
        case Mode::Invert:
            cv::bitwise_not(frame, out);
            break;
        case Mode::GaussianBlur: {
            const int k = state.blurKernel | 1;
            cv::GaussianBlur(frame, out, cv::Size(k, k), 0);
            break;
        }
        case Mode::Canny:
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            cv::GaussianBlur(gray, gray, cv::Size(5, 5), 0);
            cv::Canny(gray, gray, 50, 150);
            cv::cvtColor(gray, out, cv::COLOR_GRAY2BGR);
            break;
        case Mode::Sobel: {
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            cv::Mat gx, gy, mag;
            cv::Sobel(gray, gx, CV_16S, 1, 0);
            cv::Sobel(gray, gy, CV_16S, 0, 1);
            cv::convertScaleAbs(gx, gx);
            cv::convertScaleAbs(gy, gy);
            cv::addWeighted(gx, 0.5, gy, 0.5, 0, mag);
            cv::cvtColor(mag, out, cv::COLOR_GRAY2BGR);
            break;
        }
        case Mode::Binary:
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            cv::threshold(gray, gray, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
            cv::cvtColor(gray, out, cv::COLOR_GRAY2BGR);
            break;
        case Mode::Quantize: {
            // 4 рівні на канал: 64 кольори.
            cv::Mat lut(1, 256, CV_8U);
            for (int i = 0; i < 256; ++i) lut.at<uchar>(i) = static_cast<uchar>((i / 64) * 64 + 32);
            cv::LUT(frame, lut, out);
            break;
        }
        case Mode::Glitch:
            out = glitch(frame, tick_);
            break;
        case Mode::Cartoon:
            out = cartoon(frame);
            break;
        default:
            out = frame;
    }
    return out;
}

cv::Mat FrameProcessor::glitch(const cv::Mat& frame, long long tick) {
    // Розсування каналів R та B в різні боки + випадкові горизонтальні зсуви смуг.
    std::vector<cv::Mat> ch;
    cv::split(frame, ch);
    const int shift = 6 + static_cast<int>(6 * std::sin(tick * 0.15));
    const cv::Mat right = (cv::Mat_<double>(2, 3) << 1, 0, shift, 0, 1, 0);
    const cv::Mat left = (cv::Mat_<double>(2, 3) << 1, 0, -shift, 0, 1, 0);
    cv::warpAffine(ch[2], ch[2], right, frame.size(), cv::INTER_NEAREST, cv::BORDER_REPLICATE);
    cv::warpAffine(ch[0], ch[0], left, frame.size(), cv::INTER_NEAREST, cv::BORDER_REPLICATE);
    cv::Mat out;
    cv::merge(ch, out);

    cv::RNG rng(static_cast<uint64>(tick / 3));
    for (int i = 0; i < 4; ++i) {
        const int h = rng.uniform(4, std::max(5, frame.rows / 15));
        const int y = rng.uniform(0, frame.rows - h);
        const int dx = rng.uniform(-25, 26);
        cv::Mat band = out(cv::Rect(0, y, frame.cols, h)).clone();
        const cv::Mat m = (cv::Mat_<double>(2, 3) << 1, 0, dx, 0, 1, 0);
        cv::warpAffine(band, band, m, band.size(), cv::INTER_NEAREST, cv::BORDER_WRAP);
        band.copyTo(out(cv::Rect(0, y, frame.cols, h)));
    }
    return out;
}

cv::Mat FrameProcessor::cartoon(const cv::Mat& frame) {
    cv::Mat small, color, gray, edges, out;
    cv::pyrDown(frame, small);
    for (int i = 0; i < 3; ++i) {
        cv::Mat tmp;
        cv::bilateralFilter(small, tmp, 9, 9, 7);
        small = tmp;
    }
    cv::pyrUp(small, color, frame.size());
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::medianBlur(gray, gray, 7);
    cv::adaptiveThreshold(gray, edges, 255, cv::ADAPTIVE_THRESH_MEAN_C, cv::THRESH_BINARY, 9, 2);
    cv::cvtColor(edges, edges, cv::COLOR_GRAY2BGR);
    cv::bitwise_and(color, edges, out);
    return out;
}

void FrameProcessor::drawShapes(cv::Mat& frame, const AppState& state) const {
    auto draw = [&frame](const Shape& s, const cv::Scalar& color) {
        if (s.tool == DrawTool::Rectangle) {
            cv::rectangle(frame, s.from, s.to, color, 2, cv::LINE_AA);
        } else {
            cv::line(frame, s.from, s.to, color, 2, cv::LINE_AA);
        }
    };
    for (const auto& s : state.shapes) draw(s, cv::Scalar(0, 255, 0));
    if (state.drawing) draw(state.currentShape, cv::Scalar(0, 255, 255));
}

void FrameProcessor::drawCrosshair(cv::Mat& frame, const AppState& state) const {
    if (!state.showCrosshair) return;
    const cv::Point c(static_cast<int>(state.crosshair.x * (frame.cols - 1)),
                      static_cast<int>(state.crosshair.y * (frame.rows - 1)));
    const cv::Scalar color(0, 0, 255);
    cv::line(frame, {c.x - 20, c.y}, {c.x + 20, c.y}, color, 2, cv::LINE_AA);
    cv::line(frame, {c.x, c.y - 20}, {c.x, c.y + 20}, color, 2, cv::LINE_AA);
    cv::circle(frame, c, 10, color, 1, cv::LINE_AA);
}

void FrameProcessor::drawPicture(cv::Mat& frame, const AppState& state) const {
    if (!state.showPicture || picture_.empty()) return;
    cv::Mat pic = picture_;
    const int maxW = frame.cols / 4;
    if (pic.cols > maxW) {
        cv::resize(pic, pic, cv::Size(maxW, pic.rows * maxW / pic.cols), 0, 0, cv::INTER_AREA);
    }
    int x = static_cast<int>(state.picturePos.x * frame.cols);
    int y = static_cast<int>(state.picturePos.y * frame.rows);
    x = std::clamp(x, 0, frame.cols - pic.cols);
    y = std::clamp(y, 0, frame.rows - pic.rows);

    // Альфа-змішування картинки з кадром.
    cv::Mat roi = frame(cv::Rect(x, y, pic.cols, pic.rows));
    std::vector<cv::Mat> ch;
    cv::split(pic, ch);
    cv::Mat bgr, alpha, alpha3;
    cv::merge(std::vector<cv::Mat>{ch[0], ch[1], ch[2]}, bgr);
    ch[3].convertTo(alpha, CV_32F, 1.0 / 255);
    cv::merge(std::vector<cv::Mat>{alpha, alpha, alpha}, alpha3);
    cv::Mat roiF, bgrF;
    roi.convertTo(roiF, CV_32FC3);
    bgr.convertTo(bgrF, CV_32FC3);
    cv::Mat blended = bgrF.mul(alpha3) + roiF.mul(cv::Scalar::all(1.0) - alpha3);
    blended.convertTo(roi, CV_8UC3);
}
