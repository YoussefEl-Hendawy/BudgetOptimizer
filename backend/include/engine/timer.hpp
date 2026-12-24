#ifndef BUDGET_OPTIMIZER_ENGINE_TIMER_HPP
#define BUDGET_OPTIMIZER_ENGINE_TIMER_HPP

#include <chrono>

namespace bo {

/**
 * @brief Lightweight RAII / manual microsecond timer using std::chrono::steady_clock.
 */
class BenchmarkTimer {
public:
    BenchmarkTimer() : start_(std::chrono::steady_clock::now()) {}

    void reset() {
        start_ = std::chrono::steady_clock::now();
    }

    double elapsedMicroseconds() const {
        const auto now = std::chrono::steady_clock::now();
        return std::chrono::duration<double, std::micro>(now - start_).count();
    }

private:
    std::chrono::steady_clock::time_point start_;
};

} // namespace bo

#endif // BUDGET_OPTIMIZER_ENGINE_TIMER_HPP
