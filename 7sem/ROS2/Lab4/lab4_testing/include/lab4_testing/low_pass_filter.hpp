#pragma once

#include <vector>
#include <cmath>
#include <stdexcept>

namespace lab4_testing {

class LowPassFilter {
public:
    explicit LowPassFilter(double alpha) : alpha_(alpha), initialized_(false), value_(0.0) {
        if (alpha <= 0.0 || alpha > 1.0)
            throw std::invalid_argument("Invalid alpha");
    }

    double update(double input) {
        if (!std::isfinite(input))
            throw std::invalid_argument("Input must be finite");

        if (!initialized_) {
            value_ = input;
            initialized_ = true;
        } else {
            value_ = alpha_ * input + (1.0 - alpha_) * value_;
        }

        return value_;
    }

    std::vector<double> process(const std::vector<double>& data) {
        if (data.empty())
            throw std::invalid_argument("Input array is empty");

        std::vector<double> result;
        for (double x : data)
            result.push_back(update(x));

        return result;
    }

    void reset() {
        initialized_ = false;
        value_ = 0.0;
    }

private:
    double alpha_;
    bool initialized_;
    double value_;
};

}
