#include "KeyProcessor.hpp"

#include <algorithm>

namespace {
// Коди стрілок, що повертає cv::waitKeyEx (Linux GTK / Windows / Qt).
bool isLeft(int k) { return k == 65361 || k == 2424832 || k == 0x1000012; }
bool isUp(int k) { return k == 65362 || k == 2490368 || k == 0x1000013; }
bool isRight(int k) { return k == 65363 || k == 2555904 || k == 0x1000014; }
bool isDown(int k) { return k == 65364 || k == 2621440 || k == 0x1000015; }
}  // namespace

std::string modeName(Mode mode) {
    switch (mode) {
        case Mode::Normal: return "Normal";
        case Mode::Invert: return "Invert";
        case Mode::GaussianBlur: return "Gaussian blur";
        case Mode::Canny: return "Canny";
        case Mode::Sobel: return "Sobel";
        case Mode::Binary: return "Binarization";
        case Mode::Quantize: return "Quantization";
        case Mode::Glitch: return "Glitch";
        case Mode::Cartoon: return "Cartoon";
        default: return "?";
    }
}

KeyProcessor::KeyProcessor(AppState& state) : state_(state) {}

std::string KeyProcessor::helpText() {
    return "0-8  modes: 0 normal 1 invert 2 blur 3 canny 4 sobel\n"
           "     5 binary 6 quantize 7 glitch 8 cartoon\n"
           "Arrows  L/R rotate (smooth), U/D zoom\n"
           "X   crosshair on/off (arrows move it)\n"
           "H/V flip horizontal / vertical\n"
           "R   reset transforms   C clear drawings\n"
           "T   draw tool: rectangle / line (LMB drag)\n"
           "Wheel zoom   P picture-in-picture\n"
           "F   face detection (ResNet-10 SSD)\n"
           "G   detector: background thread / main thread\n"
           "L   artificial detector load 500 ms\n"
           "I   info overlay   F1 or ? help\n"
           "Q/Esc quit";
}

void KeyProcessor::handleArrow(int dx, int dy) {
    if (state_.arrowMode == ArrowMode::Crosshair) {
        const double step = 0.02;
        state_.crosshair.x = std::clamp(state_.crosshair.x + dx * step, 0.0, 1.0);
        state_.crosshair.y = std::clamp(state_.crosshair.y + dy * step, 0.0, 1.0);
        return;
    }
    if (dx != 0) {
        // Кожне натискання змінює швидкість обертання: поворот плавний, а не стрибкоподібний.
        state_.rotationSpeed = std::clamp(state_.rotationSpeed - dx * 0.5, -5.0, 5.0);
    }
    if (dy != 0) {
        state_.zoom = std::clamp(state_.zoom * (dy < 0 ? 1.1 : 1 / 1.1), 1.0, 8.0);
    }
}

bool KeyProcessor::process(int key) {
    if (key < 0) return false;

    if (isLeft(key)) { handleArrow(-1, 0); return true; }
    if (isRight(key)) { handleArrow(1, 0); return true; }
    if (isUp(key)) { handleArrow(0, -1); return true; }
    if (isDown(key)) { handleArrow(0, 1); return true; }
    if (key == 65470) { state_.showHelp = !state_.showHelp; return true; }  // F1

    const int ch = key & 0xFF;
    if (ch >= '0' && ch <= '8') {
        state_.mode = static_cast<Mode>(ch - '0');
        return true;
    }
    switch (ch) {
        case 27:
        case 'q': state_.running = false; break;
        case 'h': state_.flipHorizontal = !state_.flipHorizontal; break;
        case 'v': state_.flipVertical = !state_.flipVertical; break;
        case 'r':
            state_.angle = 0;
            state_.rotationSpeed = 0;
            state_.zoom = 1.0;
            state_.zoomCenter = {0.5, 0.5};
            state_.flipHorizontal = state_.flipVertical = false;
            break;
        case 'x':
            // Хрестик: показати й керувати ним стрілками або сховати й повернути стрілкам поворот/зум.
            state_.showCrosshair = state_.arrowMode != ArrowMode::Crosshair;
            state_.arrowMode = state_.showCrosshair ? ArrowMode::Crosshair : ArrowMode::Transform;
            break;
        case 'c': state_.shapes.clear(); break;
        case 't':
            state_.drawTool = state_.drawTool == DrawTool::Rectangle ? DrawTool::Line : DrawTool::Rectangle;
            break;
        case 'p': state_.showPicture = !state_.showPicture; break;
        case 'i': state_.showInfo = !state_.showInfo; break;
        case 'f': state_.faceDetection = !state_.faceDetection; break;
        case 'g': state_.threadedDetection = !state_.threadedDetection; break;
        case 'l': state_.heavyLoad = !state_.heavyLoad; break;
        case '?': state_.showHelp = !state_.showHelp; break;
        default: return false;
    }
    return true;
}
