#pragma once

#include "AppState.hpp"

// Обробляє натиснуту клавішу (результат cv::waitKeyEx) та змінює стан програми.
class KeyProcessor {
public:
    explicit KeyProcessor(AppState& state);

    // Повертає true, якщо клавішу оброблено.
    bool process(int key);

    static std::string helpText();

private:
    void handleArrow(int dx, int dy);

    AppState& state_;
};
