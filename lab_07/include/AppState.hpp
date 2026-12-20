#pragma once

#include <opencv2/core.hpp>
#include <string>
#include <vector>

// Режими обробки кадру.
enum class Mode {
    Normal,
    Invert,
    GaussianBlur,
    Canny,
    Sobel,
    Binary,
    Quantize,
    Glitch,
    Cartoon,
    Count
};

std::string modeName(Mode mode);

// Режим роботи стрілок клавіатури.
enum class ArrowMode { Transform, Crosshair };

// Інструмент малювання мишею.
enum class DrawTool { Rectangle, Line };

struct Shape {
    DrawTool tool;
    cv::Point from;
    cv::Point to;
};

// Спільний стан програми, який змінюють обробники клавіатури та миші.
struct AppState {
    Mode mode = Mode::Normal;
    ArrowMode arrowMode = ArrowMode::Transform;
    DrawTool drawTool = DrawTool::Rectangle;

    bool flipHorizontal = false;
    bool flipVertical = false;
    double angle = 0.0;        // поточний кут повороту, градуси
    double rotationSpeed = 0;  // швидкість плавного обертання, градусів за кадр
    double zoom = 1.0;
    cv::Point2d zoomCenter{0.5, 0.5};  // центр зуму у відносних координатах

    bool showCrosshair = false;
    cv::Point2d crosshair{0.5, 0.5};   // позиція хрестика у відносних координатах

    bool showInfo = true;
    bool showHelp = false;
    bool showPicture = false;          // картинка в картинці
    cv::Point2d picturePos{0.02, 0.02};

    int brightness = 0;   // слайдер яскравості, [-100; 100]
    int blurKernel = 7;   // розмір ядра розмиття (непарний)

    std::vector<Shape> shapes;
    bool drawing = false;
    Shape currentShape{DrawTool::Rectangle, {}, {}};

    // Лабораторна 7: детекція облич.
    bool faceDetection = false;  // режим детекції облич (клавіша F)
    bool threadedDetection = true;  // true - окремий потік (рівень 2), false - в основному потоці (рівень 1)
    bool heavyLoad = false;      // штучне навантаження 500 мс у детекторі
    int faceCount = 0;
    double inferenceMs = 0.0;
    double detectorFps = 0.0;

    bool running = true;
};
