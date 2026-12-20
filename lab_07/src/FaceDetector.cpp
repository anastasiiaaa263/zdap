#include "FaceDetector.hpp"

#include <chrono>
#include <stdexcept>

FaceDetector::FaceDetector(const std::string& prototxt, const std::string& weights, float confidenceThreshold)
    : threshold_(confidenceThreshold) {
    net_ = cv::dnn::readNetFromCaffe(prototxt, weights);
    if (net_.empty()) {
        throw std::runtime_error("Cannot load face detector network");
    }
}

FaceDetector::~FaceDetector() { stop(); }

void FaceDetector::start() {
    if (running_.exchange(true)) return;
    worker_ = std::thread(&FaceDetector::workerLoop, this);
}

void FaceDetector::stop() {
    if (!running_.exchange(false)) return;
    frameReady_.notify_all();
    if (worker_.joinable()) worker_.join();
    std::lock_guard<std::mutex> lock(mutex_);
    faces_.clear();
    hasNewFrame_ = false;
}

void FaceDetector::submitFrame(const cv::Mat& frame) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        frame.copyTo(pendingFrame_);  // копія: основний потік далі змінює свій кадр
        hasNewFrame_ = true;
    }
    frameReady_.notify_one();
}

std::vector<Face> FaceDetector::latestFaces() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return faces_;
}

std::vector<Face> FaceDetector::detect(const cv::Mat& frame) { return runNetwork(frame); }

void FaceDetector::workerLoop() {
    using clock = std::chrono::steady_clock;
    auto lastDone = clock::now();
    cv::Mat frame;
    while (running_) {
        {
            std::unique_lock<std::mutex> lock(mutex_);
            frameReady_.wait(lock, [this] { return hasNewFrame_ || !running_; });
            if (!running_) break;
            // Забираємо лише найновіший кадр; проміжні кадри, які прийшли під час інференсу, пропускаються.
            cv::swap(frame, pendingFrame_);
            hasNewFrame_ = false;
        }

        std::vector<Face> faces = runNetwork(frame);

        {
            std::lock_guard<std::mutex> lock(mutex_);
            faces_ = std::move(faces);
        }
        const auto now = clock::now();
        const double dt = std::chrono::duration<double>(now - lastDone).count();
        lastDone = now;
        if (dt > 0) detectionsPerSecond_ = 1.0 / dt;
    }
}

std::vector<Face> FaceDetector::runNetwork(const cv::Mat& frame) {
    const auto t0 = std::chrono::steady_clock::now();
    std::vector<Face> faces;

    cv::Mat detections;
    {
        std::lock_guard<std::mutex> lock(netMutex_);
        const cv::Mat blob = cv::dnn::blobFromImage(frame, 1.0, cv::Size(300, 300), cv::Scalar(104.0, 177.0, 123.0));
        net_.setInput(blob);
        detections = net_.forward();
    }
    if (const int delay = delayMs_; delay > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    }

    // Результат має форму [1, 1, N, 7]: [_, _, confidence, x1, y1, x2, y2] у відносних координатах.
    const cv::Mat result(detections.size[2], detections.size[3], CV_32F, detections.ptr<float>());
    const cv::Rect bounds(0, 0, frame.cols, frame.rows);
    for (int i = 0; i < result.rows; ++i) {
        const float confidence = result.at<float>(i, 2);
        if (confidence <= threshold_) continue;
        const cv::Point p1(static_cast<int>(result.at<float>(i, 3) * frame.cols),
                           static_cast<int>(result.at<float>(i, 4) * frame.rows));
        const cv::Point p2(static_cast<int>(result.at<float>(i, 5) * frame.cols),
                           static_cast<int>(result.at<float>(i, 6) * frame.rows));
        const cv::Rect box = cv::Rect(p1, p2) & bounds;
        if (box.area() > 0) faces.push_back({box, confidence});
    }

    lastInferenceMs_ = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return faces;
}
