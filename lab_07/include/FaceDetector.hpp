#pragma once

#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Face {
    cv::Rect box;
    float confidence;
};

// Детектор облич на базі ResNet-10 SSD (cv::dnn).
// Працює у фоновому потоці: основний потік передає копію кадру через submitFrame(),
// а забирає останні знайдені обличчя через latestFaces(). Обидві операції захищені м'ютексом.
// Для порівняння є і синхронний метод detect(), що виконує інференс у потоці, який його викликав.
class FaceDetector {
public:
    FaceDetector(const std::string& prototxt, const std::string& weights, float confidenceThreshold = 0.5f);
    ~FaceDetector();

    FaceDetector(const FaceDetector&) = delete;
    FaceDetector& operator=(const FaceDetector&) = delete;

    void start();
    void stop();

    // Main thread: передати копію кадру у фоновий потік.
    void submitFrame(const cv::Mat& frame);
    // Main thread: отримати останні відомі координати облич.
    std::vector<Face> latestFaces() const;

    // Синхронна детекція (рівень 1): блокує потік, що викликав.
    std::vector<Face> detect(const cv::Mat& frame);

    // Штучне навантаження (сон) у детекторі, мс: показує різницю між однопотоковим і багатопотоковим режимами.
    void setArtificialDelay(int ms) { delayMs_ = ms; }
    int artificialDelay() const { return delayMs_; }

    double lastInferenceMs() const { return lastInferenceMs_; }
    double detectionsPerSecond() const { return detectionsPerSecond_; }

private:
    void workerLoop();
    std::vector<Face> runNetwork(const cv::Mat& frame);

    cv::dnn::Net net_;
    std::mutex netMutex_;  // мережа не повинна виконуватись з двох потоків одночасно
    float threshold_;

    std::thread worker_;
    std::atomic<bool> running_{false};
    std::atomic<int> delayMs_{0};
    std::atomic<double> lastInferenceMs_{0.0};
    std::atomic<double> detectionsPerSecond_{0.0};

    mutable std::mutex mutex_;  // захищає pendingFrame_, hasNewFrame_ та faces_
    std::condition_variable frameReady_;
    cv::Mat pendingFrame_;
    bool hasNewFrame_ = false;
    std::vector<Face> faces_;
};
