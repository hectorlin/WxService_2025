#include "Message.h"
#include "HighPrecisionTimer.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <errno.h>
#include <cstring>
#include <iostream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <thread>
#include <chrono>

namespace hft {

class TestClient {
public:
    TestClient(const std::string& serverIp, uint16_t serverPort)
        : serverIp_(serverIp)
        , serverPort_(serverPort)
        , clientSocket_(-1)
        , connected_(false)
        , sequenceCounter_(0) {
    }
    
    ~TestClient() {
        disconnect();
    }
    
    bool connect() {
        if (connected_) {
            return true;
        }
        
        // Create socket
        clientSocket_ = socket(AF_INET, SOCK_STREAM, 0);
        if (clientSocket_ == -1) {
            std::cerr << "Failed to create socket: " << strerror(errno) << std::endl;
            return false;
        }
        
        // Set socket options for high performance
        int opt = 1;
        setsockopt(clientSocket_, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
        
        // Set socket buffer sizes
        int sendBufSize = 1024 * 1024; // 1MB
        int recvBufSize = 1024 * 1024; // 1MB
        setsockopt(clientSocket_, SOL_SOCKET, SO_SNDBUF, &sendBufSize, sizeof(sendBufSize));
        setsockopt(clientSocket_, SOL_SOCKET, SO_RCVBUF, &recvBufSize, sizeof(recvBufSize));
        
        // Connect to server
        struct sockaddr_in serverAddr;
        memset(&serverAddr, 0, sizeof(serverAddr));
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(serverPort_);
        
        if (inet_pton(AF_INET, serverIp_.c_str(), &serverAddr.sin_addr) <= 0) {
            std::cerr << "Invalid server IP address: " << serverIp_ << std::endl;
            close(clientSocket_);
            clientSocket_ = -1;
            return false;
        }
        
        if (::connect(clientSocket_, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            std::cerr << "Failed to connect: " << strerror(errno) << std::endl;
            close(clientSocket_);
            clientSocket_ = -1;
            return false;
        }
        
        connected_ = true;
        std::cout << "Connected to server " << serverIp_ << ":" << serverPort_ << std::endl;
        return true;
    }
    
    void disconnect() {
        if (!connected_) {
            return;
        }
        
        if (clientSocket_ != -1) {
            close(clientSocket_);
            clientSocket_ = -1;
        }
        
        connected_ = false;
        std::cout << "Disconnected from server" << std::endl;
    }
    
    uint64_t sendTestMessage(uint16_t messageType, const std::string& payload = "") {
        if (!connected_) {
            return UINT64_MAX;
        }
        
        // Create test message using ultra-compact format for maximum performance
        UltraCompactMessage msg(messageType, ++sequenceCounter_, payload.c_str(), payload.length());
        msg.timestamp = HighPrecisionTimer::now();
        
        // Send message
        if (!sendMessage(msg)) {
            return UINT64_MAX;
        }
        
        // Receive response
        UltraCompactMessage response;
        if (!receiveMessage(response)) {
            return UINT64_MAX;
        }
        
        // Calculate round-trip latency
        uint64_t currentTime = HighPrecisionTimer::now();
        uint64_t latency = currentTime - msg.timestamp;
        
        return latency;
    }
    
    void runLatencyTest(uint32_t numMessages, uint16_t messageType = 1) {
        if (!connected_) {
            std::cerr << "Not connected to server" << std::endl;
            return;
        }
        
        std::cout << "Running latency test with " << numMessages << " messages..." << std::endl;
        
        std::vector<uint64_t> latencies;
        latencies.reserve(numMessages);
        
        uint64_t startTime = HighPrecisionTimer::now();
        
        for (uint32_t i = 0; i < numMessages; ++i) {
            uint64_t latency = sendTestMessage(messageType, "Test message " + std::to_string(i));
            
            if (latency != UINT64_MAX) {
                latencies.push_back(latency);
                
                if (i % 1000 == 0) {
                    std::cout << "Message " << i << " latency: " << latency << " ns" << std::endl;
                }
            } else {
                std::cerr << "Failed to send message " << i << std::endl;
            }
            
            // Small delay to avoid overwhelming the server
            std::this_thread::sleep_for(std::chrono::microseconds(10));
        }
        
        uint64_t endTime = HighPrecisionTimer::now();
        uint64_t totalTime = endTime - startTime;
        
        // Calculate statistics
        if (!latencies.empty()) {
            std::sort(latencies.begin(), latencies.end());
            
            uint64_t totalLatency = 0;
            for (uint64_t latency : latencies) {
                totalLatency += latency;
            }
            
            uint64_t avgLatency = totalLatency / latencies.size();
            uint64_t minLatency = latencies.front();
            uint64_t maxLatency = latencies.back();
            uint64_t medianLatency = latencies[latencies.size() / 2];
            
            // Calculate percentiles
            uint64_t p95 = latencies[static_cast<size_t>(latencies.size() * 0.95)];
            uint64_t p99 = latencies[static_cast<size_t>(latencies.size() * 0.99)];
            
            std::cout << "\n=== Latency Test Results ===" << std::endl;
            std::cout << "Total Messages: " << latencies.size() << std::endl;
            std::cout << "Test Duration: " << totalTime / 1000000 << " ms" << std::endl;
            std::cout << "Average Latency: " << avgLatency << " ns (" << avgLatency / 1000.0 << " μs)" << std::endl;
            std::cout << "Minimum Latency: " << minLatency << " ns (" << minLatency / 1000.0 << " μs)" << std::endl;
            std::cout << "Maximum Latency: " << maxLatency << " ns (" << maxLatency / 1000.0 << " μs)" << std::endl;
            std::cout << "Median Latency: " << medianLatency << " ns (" << medianLatency / 1000.0 << " μs)" << std::endl;
            std::cout << "95th Percentile: " << p95 << " ns (" << p95 / 1000.0 << " μs)" << std::endl;
            std::cout << "99th Percentile: " << p99 << " ns (" << p99 / 1000.0 << " μs)" << std::endl;
            
            // Check if we meet the < 10μs target
            if (avgLatency < 10000) {
                std::cout << "✅ SUCCESS: Average latency < 10μs target achieved!" << std::endl;
            } else {
                std::cout << "❌ FAILED: Average latency > 10μs target" << std::endl;
            }
        }
    }
    
    bool isConnected() const {
        return connected_;
    }

private:
    bool sendMessage(const UltraCompactMessage& msg) {
        ssize_t bytesSent = send(clientSocket_, &msg, sizeof(msg), MSG_NOSIGNAL);
        return bytesSent == sizeof(msg);
    }
    
    bool receiveMessage(UltraCompactMessage& msg) {
        ssize_t bytesReceived = recv(clientSocket_, &msg, sizeof(msg), MSG_NOSIGNAL);
        return bytesReceived == sizeof(msg);
    }
    
    std::string serverIp_;
    uint16_t serverPort_;
    int clientSocket_;
    bool connected_;
    uint32_t sequenceCounter_;
};

} // namespace hft

int main() {
    std::cout << "HFT Socket Server Test Client" << std::endl;
    std::cout << "============================" << std::endl;
    
    hft::TestClient client("127.0.0.1", 8080);
    
    if (!client.connect()) {
        std::cerr << "Failed to connect to server" << std::endl;
        return 1;
    }
    
    // Run latency test
    std::cout << "Starting latency test..." << std::endl;
    client.runLatencyTest(10000, 1); // 10,000 messages
    
    // Disconnect
    client.disconnect();
    
    return 0;
} 