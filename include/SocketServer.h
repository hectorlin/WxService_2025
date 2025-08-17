#pragma once

#include "IService.h"
#include "Singleton.h"
#include "Message.h"
#include "HighPrecisionTimer.h"
#include "LockFreeQueue.h"
#include "LockFreeStats.h"
#include "CpuAffinity.h"
#include "MemoryPool.h"
#include "SimdProcessor.h"
#include "AdvancedSimdProcessor.h"
#include "ZeroCopyBuffer.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <thread>
#include <atomic>
#include <vector>
#include <memory>

namespace hft {

/**
 * @brief High-performance socket server for HFT
 * Implements Service + Singleton architecture
 * Target: < 10μs latency
 */
class SocketServer : public IService, public Singleton<SocketServer> {
    friend class Singleton<SocketServer>;
    
public:
    ~SocketServer() override;
    
    // IService interface implementation
    bool initialize() override;
    bool start() override;
    void stop() override;
    bool isRunning() const override;
    std::string getName() const override;
    
    /**
     * @brief Get latency statistics
     */
    std::string getLatencyStats() const;
    
    /**
     * @brief Set server port
     */
    void setPort(uint16_t port);
    
    /**
     * @brief Set maximum connections
     */
    void setMaxConnections(uint32_t maxConnections);
    
    /**
     * @brief Get server status
     */
    std::string getStatus() const;
    
    /**
     * @brief Get lock-free statistics
     */
    std::string getLockFreeStats() const;
    
    /**
     * @brief Enable CPU affinity optimization
     */
    void enableCpuAffinity(bool enable);
    
    /**
     * @brief Use compact message format for ultra-low latency
     */
    void useCompactMessages(bool enable);
    
    /**
     * @brief Get current message size
     */
    size_t getMessageSize() const;
    
    /**
     * @brief Enable memory pooling for better performance
     */
    void enableMemoryPooling(bool enable);
    
    /**
     * @brief Enable SIMD processing for vectorized operations
     */
    void enableSimdProcessing(bool enable);
    
    /**
     * @brief Get memory pool statistics
     */
    std::string getMemoryPoolStats() const;
    
    /**
     * @brief Enable ultra-compact message format for maximum performance
     */
    void enableUltraCompactMessages(bool enable);
    
    /**
     * @brief Enable zero-copy buffers for ultra-low latency
     */
    void enableZeroCopyBuffers(bool enable);
    
    /**
     * @brief Get zero-copy buffer statistics
     */
    std::string getZeroCopyBufferStats() const;

public:
    SocketServer();
    
    void serverLoop();
    void handleClient(int clientSocket);
    bool sendMessage(int clientSocket, const Message& msg);
    bool receiveMessage(int clientSocket, Message& msg);
    bool sendCompactMessage(int clientSocket, const CompactMessage& msg);
    bool receiveCompactMessage(int clientSocket, CompactMessage& msg);
    bool sendUltraCompactMessage(int clientSocket, const UltraCompactMessage& msg);
    bool receiveUltraCompactMessage(int clientSocket, UltraCompactMessage& msg);
    void updateLatencyStats(uint64_t latency);
    
    // Configuration
    uint16_t port_;
    uint32_t maxConnections_;
    int serverSocket_;
    
    // State
    std::atomic<bool> running_;
    std::atomic<bool> initialized_;
    
    // Threading
    std::thread serverThread_;
    std::vector<std::thread> clientThreads_;
    
    // Statistics - Lock-free implementation
    LockFreeStats lockFreeStats_;
    
    // Message queue - Lock-free implementation with configurable message type
    LockFreeQueue<Message, 65536> messageQueue_; // 64K message capacity
    LockFreeQueue<CompactMessage, 131072> compactMessageQueue_; // 128K compact message capacity
    
    // Message format configuration
    bool useCompactFormat_{false};
    bool useUltraCompactFormat_{false};
    
    // Memory pooling for performance
    MemoryPool<Message> messagePool_;
    MemoryPool<CompactMessage> compactMessagePool_;
    MemoryPool<UltraCompactMessage> ultraCompactMessagePool_;
    bool memoryPoolingEnabled_{true};
    
    // Zero-copy buffers for ultra-low latency
    TypedZeroCopyBuffer<UltraCompactMessage> zeroCopyBuffer_;
    bool zeroCopyBuffersEnabled_{false};
    
    // SIMD processing for vectorized operations
    bool simdProcessingEnabled_{true};
    
    // Connection management - Lock-free
    std::atomic<int> connectionCount_{0};
    std::vector<int> clientSockets_;
    
    // CPU affinity optimization
    CpuAffinity cpuAffinity_;
    bool cpuAffinityEnabled_{true};
};

} // namespace hft 