#pragma once

#include <vector>
#include <queue>
#include <mutex>
#include <memory>
#include <cstdint>
#include <cstring>

namespace hft {

/**
 * @brief Memory pool for pre-allocated message buffers
 * Eliminates dynamic memory allocation overhead for HFT performance
 */
template<typename T>
class MemoryPool {
public:
    explicit MemoryPool(size_t poolSize = 10000) 
        : poolSize_(poolSize)
        , allocated_(0) {
        preallocatePool();
    }
    
    ~MemoryPool() = default;
    
    /**
     * @brief Get a message buffer from the pool
     * @return Pointer to pre-allocated message buffer
     */
    T* acquire() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (freeBuffers_.empty()) {
            // Pool exhausted, allocate new buffer
            T* newBuffer = new T();
            allocated_++;
            return newBuffer;
        }
        
        T* buffer = freeBuffers_.front();
        freeBuffers_.pop();
        allocated_++;
        return buffer;
    }
    
    /**
     * @brief Return a message buffer to the pool
     * @param buffer Pointer to message buffer to return
     */
    void release(T* buffer) {
        if (!buffer) return;
        
        // Reset buffer state
        std::memset(buffer, 0, sizeof(T));
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (freeBuffers_.size() < poolSize_) {
            freeBuffers_.push(buffer);
        } else {
            // Pool is full, delete buffer
            delete buffer;
        }
        
        allocated_--;
    }
    
    /**
     * @brief Get pool statistics
     */
    struct PoolStats {
        size_t totalBuffers;
        size_t allocatedBuffers;
        size_t freeBuffers;
        size_t poolSize;
    };
    
    PoolStats getStats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return {
            allocated_ + freeBuffers_.size(),
            allocated_,
            freeBuffers_.size(),
            poolSize_
        };
    }
    
    /**
     * @brief Get memory usage in bytes
     */
    size_t getMemoryUsage() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return (allocated_ + freeBuffers_.size()) * sizeof(T);
    }

private:
    void preallocatePool() {
        for (size_t i = 0; i < poolSize_; ++i) {
            T* buffer = new T();
            freeBuffers_.push(buffer);
        }
    }
    
    const size_t poolSize_;
    size_t allocated_;
    std::queue<T*> freeBuffers_;
    mutable std::mutex mutex_;
};

// Lock-free memory pool removed for simplicity - using regular MemoryPool instead

} // namespace hft 