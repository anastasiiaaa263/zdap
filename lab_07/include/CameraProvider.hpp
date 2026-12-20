#pragma once

#include <opencv2/videoio.hpp>
#include <string>

// Джерело кадрів: веб-камера або відеофайл (для відеофайлу відтворення зациклюється).
class CameraProvider {
public:
    explicit CameraProvider(int cameraIndex);
    explicit CameraProvider(const std::string& videoPath);

    bool isOpened() const;
    cv::Mat getFrame();
    double sourceFps() const;

private:
    cv::VideoCapture capture_;
    bool isFile_ = false;
};
