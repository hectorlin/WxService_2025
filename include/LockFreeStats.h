#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <sstream>

namespace hft {

/**
 * @brief Lock-free statistics collector for HFT performance metrics
 * Uses atomic operations to eliminate mutex contention
 */
class LockFreeStats {
public:
    LockFreeStats() 
        : totalMessages_(0)
        , totalLatency_(0)
        , minLatency_(UINT64_MAX)
        , maxLatency_(0) {
    }
    
    void updateLatency(uint64_t latency) {
        totalMessages_.fetch_add(1, std::memory_order_relaxed);
        totalLatency_.fetch_add(latency, std::memory_order_relaxed);
        
        // Update min latency
        uint64_t currentMin = minLatency_.load(std::memory_order_relaxed);
        while (latency < currentMin && 
               !minLatency_.compare_exchange_weak(currentMin, latency, 
                                                std::memory_order_relaxed)) {
            // Retry if value changed
        }
        
        // Update max latency
        uint64_t currentMax = maxLatency_.load(std::memory_order_relaxed);
        while (latency > currentMax && 
               !maxLatency_.compare_exchange_weak(currentMax, latency, 
                                                std::memory_order_relaxed)) {
            // Retry if value changed
        }
    }
    
    uint64_t getTotalMessages() const {
        return totalMessages_.load(std::memory_order_relaxed);
    }
    
    uint64_t getTotalLatency() const {
        return totalLatency_.load(std::memory_order_relaxed);
    }
    
    uint64_t getMinLatency() const {
        return minLatency_.load(std::memory_order_relaxed);
    }
    
    uint64_t getMaxLatency() const {
        return maxLatency_.load(std::memory_order_relaxed);
    }
    
    uint64_t getAverageLatency() const {
        uint64_t total = totalMessages_.load(std::memory_order_relaxed);
        if (total == 0) return 0;
        return totalLatency_.load(std::memory_order_relaxed) / total;
    }
    
    std::string getStatsString() const {
        std::ostringstream oss;
        uint64_t total = totalMessages_.load(std::memory_order_relaxed);
        
        if (total > 0) {
            uint64_t avgLatency = getAverageLatency();
            uint64_t min = getMinLatency();
            uint64_t max = getMaxLatency();
            
            oss << "LockFree Stats - "
                << "Messages: " << total
                << ", Avg: " << avgLatency << " ns"
                << ", Min: " << (min == UINT64_MAX ? 0 : min) << " ns"
                << ", Max: " << max << " ns";
        } else {
            oss << "LockFree Stats - No messages processed";
        }
        
        return oss.str();
    }
    
    void reset() {
        totalMessages_.store(0, std::memory_order_relaxed);
        totalLatency_.store(0, std::memory_order_relaxed);
        minLatency_.store(UINT64_MAX, std::memory_order_relaxed);
        maxLatency_.store(0, std::memory_order_relaxed);
    }

private:
    std::atomic<uint64_t> totalMessages_;
    std::atomic<uint64_t> totalLatency_;
    std::atomic<uint64_t> minLatency_;
    std::atomic<uint64_t> maxLatency_;
};

} // namespace hft 