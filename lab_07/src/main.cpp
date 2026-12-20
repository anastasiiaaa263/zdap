#include "AppState.hpp"
#include "CameraProvider.hpp"
#include "Display.hpp"
#include "FaceDetector.hpp"
#include "FrameProcessor.hpp"
#include "InfoOverlay.hpp"
#include "KeyProcessor.hpp"
#include "MouseHandler.hpp"

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {
constexpr int kHeavyLoadMs = 500;

void printUsage(const char* prog) {
    std::cout << "Usage: " << prog << " [--camera N] [--video PATH] [--picture PATH] [--models DIR]\n"
              << "  --camera N      camera index (default 0)\n"
              << "  --video PATH    use a video file instead of the camera\n"
              << "  --picture PATH  PNG for picture-in-picture (default assets/picture.png)\n"
              << "  --models DIR    directory with deploy.prototxt and the caffemodel (default models)\n"
              << "  --face          start with face detection enabled\n";
}

void drawFaces(cv::Mat& frame, const std::vector<Face>& faces) {
    for (const auto& f : faces) {
        cv::rectangle(frame, f.box, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
        std::ostringstream label;
        label << "Face " << std::fixed << std::setprecision(0) << f.confidence * 100 << "%";
        const cv::Point org(f.box.x, std::max(14, f.box.y - 6));
        cv::putText(frame, label.str(), org, cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 1, cv::LINE_AA);
    }
}
}  // namespace

int main(int argc, char** argv) {
    int cameraIndex = 0;
    std::string videoPath;
    std::string picturePath = "assets/picture.png";
    std::string modelsDir = "models";
    bool faceOnStart = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--camera" && i + 1 < argc) {
            cameraIndex = std::stoi(argv[++i]);
        } else if (arg == "--video" && i + 1 < argc) {
            videoPath = argv[++i];
        } else if (arg == "--picture" && i + 1 < argc) {
            picturePath = argv[++i];
        } else if (arg == "--models" && i + 1 < argc) {
            modelsDir = argv[++i];
        } else if (arg == "--face") {
            faceOnStart = true;
        } else {
            printUsage(argv[0]);
            return arg == "--help" || arg == "-h" ? 0 : 1;
        }
    }

    std::unique_ptr<FaceDetector> detector;
    try {
        detector = std::make_unique<FaceDetector>(modelsDir + "/deploy.prototxt",
                                                  modelsDir + "/res10_300x300_ssd_iter_140000.caffemodel");
    } catch (const std::exception& e) {
        std::cerr << "Error: cannot load face detector from '" << modelsDir << "' (" << e.what()
                  << "). Run ./preinstall.sh to download the model.\n";
        return 1;
    }

    auto camera = videoPath.empty() ? std::make_unique<CameraProvider>(cameraIndex)
                                    : std::make_unique<CameraProvider>(videoPath);
    if (!camera->isOpened()) {
        std::cerr << "Error: cannot open " << (videoPath.empty() ? "camera " + std::to_string(cameraIndex) : videoPath)
                  << "\n";
        return 1;
    }

    AppState state;
    state.faceDetection = faceOnStart;
    Display display("Lab 7: face detection");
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

        cv::Mat prepared = processor.prepare(frame, state);

        std::vector<Face> faces;
        if (state.faceDetection) {
            detector->setArtificialDelay(state.heavyLoad ? kHeavyLoadMs : 0);
            if (state.threadedDetection) {
                detector->start();                 // no-op, якщо потік уже працює
                detector->submitFrame(prepared);   // копія кадру під м'ютексом
                faces = detector->latestFaces();   // останні координати під м'ютексом
                state.detectorFps = detector->detectionsPerSecond();
            } else {
                detector->stop();
                const auto t0 = std::chrono::steady_clock::now();
                faces = detector->detect(prepared);  // блокує основний потік
                const double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                state.detectorFps = dt > 0 ? 1.0 / dt : 0.0;
            }
            state.faceCount = static_cast<int>(faces.size());
            state.inferenceMs = detector->lastInferenceMs();
        } else {
            detector->stop();
        }

        cv::Mat result = processor.finish(prepared, state);
        drawFaces(result, faces);
        overlay.tick();
        overlay.draw(result, state);
        display.show(result);

        keys.process(cv::waitKeyEx(1));
        if (!display.isOpen()) break;
    }
    detector->stop();
    return 0;
}
