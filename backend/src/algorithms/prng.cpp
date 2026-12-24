#include "algorithms/prng.hpp"

#include <cmath>

namespace bo {

namespace {
constexpr std::uint64_t kDefaultNonZeroSeed = 0x9E3779B97F4A7C15ULL;
constexpr double kPi = 3.14159265358979323846;
} // namespace

Xorshift64PRNG::Xorshift64PRNG(std::uint64_t s) {
    seed(s);
}

void Xorshift64PRNG::seed(std::uint64_t s) {
    // SplitMix64 avalanche step ensures small seeds (e.g., 1, 42) produce rich initial bits.
    std::uint64_t z = (s == 0) ? kDefaultNonZeroSeed : s;
    z += 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    state_ = z ^ (z >> 31);
    if (state_ == 0) {
        state_ = kDefaultNonZeroSeed;
    }
}

std::uint64_t Xorshift64PRNG::nextUInt64() {
    std::uint64_t x = state_;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    state_ = x;
    return x * 0x2545F4914F6CDD1DULL;
}

int Xorshift64PRNG::nextInt(int minVal, int maxVal) {
    if (minVal >= maxVal) {
        return minVal;
    }
    const std::uint64_t span = static_cast<std::uint64_t>(maxVal - minVal) + 1ULL;
    return minVal + static_cast<int>(nextUInt64() % span);
}

double Xorshift64PRNG::nextDouble01() {
    // Use top 53 bits for IEEE-754 double precision mantissa in [0, 1).
    const std::uint64_t top53 = nextUInt64() >> 11;
    return static_cast<double>(top53) * (1.0 / 9007199254740992.0);
}

double Xorshift64PRNG::nextStandardNormal() {
    // Box-Muller transform implemented from scratch using std::log / std::sqrt / std::cos.
    double u1 = nextDouble01();
    if (u1 < 1e-12) {
        u1 = 1e-12;
    }
    const double u2 = nextDouble01();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * kPi * u2);
}

} // namespace bo
