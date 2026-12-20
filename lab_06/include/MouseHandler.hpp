#pragma once

#include "AppState.hpp"

#include <string>

// Обробка подій миші: малювання прямокутників/ліній (ЛКМ), зум колесом,
// переміщення картинки в картинці (ПКМ).
class MouseHandler {
public:
    MouseHandler(AppState& state, const std::string& windowName);

    void setFrameSize(int width, int height);

private:
    static void onMouse(int event, int x, int y, int flags, void* userdata);
    void handle(int event, int x, int y, int flags);

    AppState& state_;
    int width_ = 640;
    int height_ = 480;
};
