#include "CameraProvider.hpp"

CameraProvider::CameraProvider(int cameraIndex) : capture_(cameraIndex) {
    if (capture_.isOpened()) {
        capture_.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        capture_.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
    }
}

CameraProvider::CameraProvider(const std::string& videoPath) : capture_(videoPath), isFile_(true) {}

bool CameraProvider::isOpened() const { return capture_.isOpened(); }

cv::Mat CameraProvider::getFrame() {
    cv::Mat frame;
    if (!capture_.read(frame) && isFile_) {
        capture_.set(cv::CAP_PROP_POS_FRAMES, 0);
        capture_.read(frame);
    }
    return frame;
}

double CameraProvider::sourceFps() const { return capture_.get(cv::CAP_PROP_FPS); }
