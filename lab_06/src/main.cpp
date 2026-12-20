#include "AppState.hpp"
#include "CameraProvider.hpp"
#include "Display.hpp"
#include "FrameProcessor.hpp"
#include "InfoOverlay.hpp"
#include "KeyProcessor.hpp"
#include "MouseHandler.hpp"

#include <opencv2/highgui.hpp>

#include <iostream>
#include <memory>
#include <string>

namespace {
void printUsage(const char* prog) {
    std::cout << "Usage: " << prog << " [--camera N] [--video PATH] [--picture PATH]\n"
              << "  --camera N      camera index (default 0)\n"
              << "  --video PATH    use a video file instead of the camera\n"
              << "  --picture PATH  PNG for picture-in-picture (default assets/picture.png)\n";
}
}  // namespace

int main(int argc, char** argv) {
    int cameraIndex = 0;
    std::string videoPath;
    std::string picturePath = "assets/picture.png";
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--camera" && i + 1 < argc) {
            cameraIndex = std::stoi(argv[++i]);
        } else if (arg == "--video" && i + 1 < argc) {
            videoPath = argv[++i];
        } else if (arg == "--picture" && i + 1 < argc) {
            picturePath = argv[++i];
        } else {
            printUsage(argv[0]);
            return arg == "--help" || arg == "-h" ? 0 : 1;
        }
    }

    auto camera = videoPath.empty() ? std::make_unique<CameraProvider>(cameraIndex)
                                    : std::make_unique<CameraProvider>(videoPath);
    if (!camera->isOpened()) {
        std::cerr << "Error: cannot open " << (videoPath.empty() ? "camera " + std::to_string(cameraIndex) : videoPath)
                  << "\n";
        return 1;
    }

    AppState state;
    Display display("Lab 6: OpenCV camera");
    KeyProcessor keys(state);
    MouseHandler mouse(state, display.name());
    FrameProcessor processor(picturePath);
    InfoOverlay overlay;

    std::cout << KeyProcessor::helpText() << std::endl;

    while (state.running) {
        cv::Mat frame = camera->getFrame();
        if (frame.empty()) {
            std::cerr << "Error: empty frame from source\n";
            break;
        }
        mouse.setFrameSize(frame.cols, frame.rows);
        display.readControls(state);

        cv::Mat result = processor.process(frame, state);
        overlay.tick();
        overlay.draw(result, state);
        display.show(result);

        keys.process(cv::waitKeyEx(1));
        if (!display.isOpen()) break;
    }
    return 0;
}
