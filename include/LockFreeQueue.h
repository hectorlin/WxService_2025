#pragma once

#include <atomic>
#include <cstdint>
#include <array>

namespace hft {

/**
 * @brief Lock-free circular queue for high-performance message processing
 * Uses atomic operations to eliminate mutex contention
 */
template<typename T, size_t SIZE>
class LockFreeQueue {
    static_assert(SIZE > 0 && (SIZE & (SIZE - 1)) == 0, "Size must be a power of 2");
    
public:
    LockFreeQueue() : head_(0), tail_(0) {}
    
    bool push(const T& item) {
        size_t currentTail = tail_.load(std::memory_order_relaxed);
        size_t nextTail = (currentTail + 1) & (SIZE - 1);
        
        if (nextTail == head_.load(std::memory_order_acquire)) {
            return false; // Queue is full
        }
        
        buffer_[currentTail] = item;
        tail_.store(nextTail, std::memory_order_release);
        return true;
    }
    
    bool pop(T& item) {
        size_t currentHead = head_.load(std::memory_order_relaxed);
        
        if (currentHead == tail_.load(std::memory_order_acquire)) {
            return false; // Queue is empty
        }
        
        item = buffer_[currentHead];
        head_.store((currentHead + 1) & (SIZE - 1), std::memory_order_release);
        return true;
    }
    
    bool empty() const {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }
    
    bool full() const {
        size_t nextTail = (tail_.load(std::memory_order_acquire) + 1) & (SIZE - 1);
        return nextTail == head_.load(std::memory_order_acquire);
    }
    
    size_t size() const {
        size_t head = head_.load(std::memory_order_acquire);
        size_t tail = tail_.load(std::memory_order_acquire);
        return (tail - head) & (SIZE - 1);
    }
    
    size_t capacity() const {
        return SIZE - 1;
    }

private:
    std::array<T, SIZE> buffer_;
    std::atomic<size_t> head_;
    std::atomic<size_t> tail_;
    
    static constexpr size_t MASK = SIZE - 1;
};

} // namespace hft 