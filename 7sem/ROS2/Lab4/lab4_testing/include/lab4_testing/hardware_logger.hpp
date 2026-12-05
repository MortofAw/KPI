#pragma once

#include <string>

class HardwareLogger {
public:
    virtual ~HardwareLogger() = default;

    virtual void logCriticalFault(
        const std::string& reason, float voltage) = 0;

    virtual void setStatusLed(int color_code) = 0;
};

enum StatusLed {
    RED = 0,
    GREEN = 1
};

