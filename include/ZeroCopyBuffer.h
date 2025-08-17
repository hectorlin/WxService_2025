#pragma once

#include <vector>
#include <memory>
#include <cstdint>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>

namespace hft {

/**
 * @brief Zero-copy buffer manager for ultra-low latency HFT
 * Uses memory mapping and pre-allocated buffers to eliminate copying
 */
class ZeroCopyBuffer {
public:
    explicit ZeroCopyBuffer(size_t bufferSize = 64, size_t numBuffers = 10000)
        : bufferSize_(bufferSize)
        , numBuffers_(numBuffers)
        , pageSize_(getpagesize()) {
        initializeBuffers();
    }
    
    ~ZeroCopyBuffer() {
        cleanupBuffers();
    }
    
    /**
     * @brief Get a buffer from the pool
     */
    void* acquire() {
        if (freeBuffers_.empty()) {
            return nullptr; // Pool exhausted
        }
        
        void* buffer = freeBuffers_.back();
        freeBuffers_.pop_back();
        return buffer;
    }
    
    /**
     * @brief Return a buffer to the pool
     */
    void release(void* buffer) {
        if (buffer && freeBuffers_.size() < numBuffers_) {
            // Reset buffer content
            std::memset(buffer, 0, bufferSize_);
            freeBuffers_.push_back(buffer);
        }
    }
    
    /**
     * @brief Get buffer size
     */
    size_t getBufferSize() const { return bufferSize_; }
    
    /**
     * @brief Get number of available buffers
     */
    size_t getAvailableBuffers() const { return freeBuffers_.size(); }
    
    /**
     * @brief Get total number of buffers
     */
    size_t getTotalBuffers() const { return numBuffers_; }

private:
    void initializeBuffers() {
        // Calculate aligned buffer size
        size_t alignedSize = (bufferSize_ + pageSize_ - 1) & ~(pageSize_ - 1);
        
        // Allocate memory pool
        size_t totalSize = alignedSize * numBuffers_;
        
        // Use mmap for large memory allocation
        void* memoryPool = mmap(nullptr, totalSize, 
                               PROT_READ | PROT_WRITE,
                               MAP_PRIVATE | MAP_ANONYMOUS | MAP_HUGETLB,
                               -1, 0);
        
        if (memoryPool == MAP_FAILED) {
            // Fallback to regular allocation
            memoryPool = std::aligned_alloc(pageSize_, totalSize);
        }
        
        if (!memoryPool) {
            throw std::bad_alloc();
        }
        
        // Lock memory to prevent swapping
        mlock(memoryPool, totalSize);
        
        // Initialize buffer pointers
        char* poolPtr = static_cast<char*>(memoryPool);
        for (size_t i = 0; i < numBuffers_; ++i) {
            void* buffer = poolPtr + (i * alignedSize);
            freeBuffers_.push_back(buffer);
        }
        
        memoryPool_ = memoryPool;
        totalSize_ = totalSize;
    }
    
    void cleanupBuffers() {
        if (memoryPool_) {
            munlock(memoryPool_, totalSize_);
            munmap(memoryPool_, totalSize_);
            memoryPool_ = nullptr;
        }
    }
    
    const size_t bufferSize_;
    const size_t numBuffers_;
    const size_t pageSize_;
    
    std::vector<void*> freeBuffers_;
    void* memoryPool_{nullptr};
    size_t totalSize_{0};
};

/**
 * @brief Template-based zero-copy buffer for specific message types
 */
template<typename T>
class TypedZeroCopyBuffer {
public:
    explicit TypedZeroCopyBuffer(size_t numBuffers = 10000)
        : buffer_(sizeof(T), numBuffers) {}
    
    T* acquire() {
        return static_cast<T*>(buffer_.acquire());
    }
    
    void release(T* buffer) {
        buffer_.release(buffer);
    }
    
    size_t getAvailableBuffers() const { return buffer_.getAvailableBuffers(); }
    size_t getTotalBuffers() const { return buffer_.getTotalBuffers(); }
    size_t getBufferSize() const { return buffer_.getBufferSize(); }

private:
    ZeroCopyBuffer buffer_;
};

/**
 * @brief Lock-free zero-copy buffer using atomic operations
 */
template<typename T>
class LockFreeZeroCopyBuffer {
public:
    explicit LockFreeZeroCopyBuffer(size_t numBuffers = 10000)
        : numBuffers_(numBuffers)
        , bufferSize_(sizeof(T)) {
        initializeBuffers();
    }
    
    ~LockFreeZeroCopyBuffer() {
        cleanupBuffers();
    }
    
    T* acquire() {
        size_t current = head_.load(std::memory_order_relaxed);
        size_t next;
        
        do {
            if (current >= numBuffers_) {
                return nullptr; // Pool exhausted
            }
            next = current + 1;
        } while (!head_.compare_exchange_weak(current, next, 
                                            std::memory_order_acquire,
                                            std::memory_order_relaxed));
        
        return &buffers_[current];
    }
    
    void release(T* buffer) {
        if (!buffer) return;
        
        // Calculate buffer index
        size_t index = buffer - &buffers_[0];
        if (index >= numBuffers_) return;
        
        // Reset buffer
        std::memset(buffer, 0, sizeof(T));
        
        // Add back to free list (simple approach)
        // In production, use a proper lock-free stack
        freeIndices_.push_back(index);
    }
    
    size_t getAvailableBuffers() const { 
        return numBuffers_ - head_.load(std::memory_order_relaxed); 
    }
    
    size_t getTotalBuffers() const { return numBuffers_; }

private:
    void initializeBuffers() {
        // Allocate aligned memory
        size_t pageSize = getpagesize();
        size_t alignedSize = (bufferSize_ + pageSize - 1) & ~(pageSize - 1);
        
        size_t totalSize = alignedSize * numBuffers_;
        
        void* memory = std::aligned_alloc(pageSize, totalSize);
        if (!memory) {
            throw std::bad_alloc();
        }
        
        // Lock memory
        mlock(memory, totalSize);
        
        // Initialize buffers
        buffers_ = static_cast<T*>(memory);
        head_.store(0, std::memory_order_relaxed);
    }
    
    void cleanupBuffers() {
        if (buffers_) {
            munlock(buffers_, numBuffers_ * sizeof(T));
            std::free(buffers_);
            buffers_ = nullptr;
        }
    }
    
    const size_t numBuffers_;
    const size_t bufferSize_;
    
    T* buffers_{nullptr};
    std::atomic<size_t> head_{0};
    std::vector<size_t> freeIndices_; // Simple free list
};

} // namespace hft 