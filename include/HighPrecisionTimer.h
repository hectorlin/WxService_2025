#pragma once

#include <cstdint>
#include <chrono>
#include <thread>

namespace hft {

/**
 * @brief High-precision timer for HFT latency measurement
 */
class HighPrecisionTimer {
public:
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = Clock::time_point;
    using Duration = std::chrono::nanoseconds;
    
    HighPrecisionTimer() = default;
    
    static uint64_t now() {
        return std::chrono::duration_cast<Duration>(
            Clock::now().time_since_epoch()
        ).count();
    }
    
    static uint64_t getTsc() {
        #if defined(__x86_64__) || defined(__i386__)
            uint32_t hi, lo;
            __asm__ __volatile__ ("rdtsc" : "=a"(lo), "=d"(hi));
            return ((uint64_t)hi << 32) | lo;
        #else
            return now();
        #endif
    }
};

} // namespace hft 