#include "SocketServer.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <cstring>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <mutex>

namespace hft {

SocketServer::SocketServer()
    : port_(8080)
    , maxConnections_(1000)
    , serverSocket_(-1)
    , running_(false)
    , initialized_(false) {
}

SocketServer::~SocketServer() {
    stop();
}

bool SocketServer::initialize() {
    if (initialized_) {
        return true;
    }
    
    // Create server socket
    serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket_ == -1) {
        std::cerr << "Failed to create socket: " << strerror(errno) << std::endl;
        return false;
    }
    
    // Set socket options for high performance
    int opt = 1;
    setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
    
    // Set TCP_NODELAY for low latency
    setsockopt(serverSocket_, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
    
    // Set socket buffer sizes
    int sendBufSize = 1024 * 1024; // 1MB
    int recvBufSize = 1024 * 1024; // 1MB
    setsockopt(serverSocket_, SOL_SOCKET, SO_SNDBUF, &sendBufSize, sizeof(sendBufSize));
    setsockopt(serverSocket_, SOL_SOCKET, SO_RCVBUF, &recvBufSize, sizeof(recvBufSize));
    
    // Set non-blocking mode
    int flags = fcntl(serverSocket_, F_GETFL, 0);
    fcntl(serverSocket_, F_SETFL, flags | O_NONBLOCK);
    
    // Bind socket
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port_);
    
    if (bind(serverSocket_, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind socket: " << strerror(errno) << std::endl;
        close(serverSocket_);
        return false;
    }
    
    // Listen for connections
    if (listen(serverSocket_, SOMAXCONN) < 0) {
        std::cerr << "Failed to listen: " << strerror(errno) << std::endl;
        close(serverSocket_);
        return false;
    }
    
    initialized_ = true;
    return true;
}

bool SocketServer::start() {
    if (!initialized_ || running_) {
        return false;
    }
    
    running_ = true;
    serverThread_ = std::thread(&SocketServer::serverLoop, this);
    
    // Apply CPU affinity optimization if enabled
    if (cpuAffinityEnabled_) {
        cpuAffinity_.setOptimalAffinity(serverThread_, clientThreads_);
    }
    
    std::cout << "HFT Socket Server started on port " << port_ << std::endl;
    return true;
}

void SocketServer::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    // Close server socket
    if (serverSocket_ != -1) {
        close(serverSocket_);
        serverSocket_ = -1;
    }
    
    // Close client sockets
    for (int socket : clientSockets_) {
        close(socket);
    }
    clientSockets_.clear();
    
    // Join threads
    if (serverThread_.joinable()) {
        serverThread_.join();
    }
    
    for (auto& thread : clientThreads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    clientThreads_.clear();
    
    initialized_ = false;
    std::cout << "HFT Socket Server stopped" << std::endl;
}

bool SocketServer::isRunning() const {
    return running_;
}

std::string SocketServer::getName() const {
    return "HFT Socket Server";
}

std::string SocketServer::getLatencyStats() const {
    return lockFreeStats_.getStatsString();
}

std::string SocketServer::getLockFreeStats() const {
    return lockFreeStats_.getStatsString();
}

std::string SocketServer::getStatus() const {
    std::ostringstream oss;
    oss << "Status: " << (running_ ? "Running" : "Stopped")
        << ", Port: " << port_
        << ", Connections: " << connectionCount_.load()
        << ", Messages: " << lockFreeStats_.getTotalMessages();
    return oss.str();
}

void SocketServer::setPort(uint16_t port) {
    port_ = port;
}

void SocketServer::setMaxConnections(uint32_t maxConnections) {
    maxConnections_ = maxConnections;
}

void SocketServer::enableCpuAffinity(bool enable) {
    cpuAffinityEnabled_ = enable;
    if (enable) {
        cpuAffinity_.printCpuInfo();
    }
}

void SocketServer::useCompactMessages(bool enable) {
    useCompactFormat_ = enable;
    std::cout << "Using " << (enable ? "compact" : "standard") << " message format" << std::endl;
    std::cout << "Message size: " << getMessageSize() << " bytes" << std::endl;
}

size_t SocketServer::getMessageSize() const {
    if (useUltraCompactFormat_) {
        return sizeof(UltraCompactMessage);
    } else if (useCompactFormat_) {
        return sizeof(CompactMessage);
    } else {
        return sizeof(Message);
    }
}

void SocketServer::enableMemoryPooling(bool enable) {
    memoryPoolingEnabled_ = enable;
    std::cout << "Memory pooling " << (enable ? "enabled" : "disabled") << std::endl;
}

void SocketServer::enableSimdProcessing(bool enable) {
    simdProcessingEnabled_ = enable;
    std::cout << "SIMD processing " << (enable ? "enabled" : "disabled") << std::endl;
}

std::string SocketServer::getMemoryPoolStats() const {
    std::ostringstream oss;
    
    if (useUltraCompactFormat_) {
        auto stats = ultraCompactMessagePool_.getStats();
        oss << "Ultra-Compact Message Pool - "
            << "Total: " << stats.totalBuffers
            << ", Allocated: " << stats.allocatedBuffers
            << ", Free: " << stats.freeBuffers
            << ", Memory: " << ultraCompactMessagePool_.getMemoryUsage() / 1024 << " KB";
    } else if (useCompactFormat_) {
        auto stats = compactMessagePool_.getStats();
        oss << "Compact Message Pool - "
            << "Total: " << stats.totalBuffers
            << ", Allocated: " << stats.allocatedBuffers
            << ", Free: " << stats.freeBuffers
            << ", Memory: " << compactMessagePool_.getMemoryUsage() / 1024 << " KB";
    } else {
        auto stats = messagePool_.getStats();
        oss << "Standard Message Pool - "
            << "Total: " << stats.totalBuffers
            << ", Allocated: " << stats.allocatedBuffers
            << ", Free: " << stats.freeBuffers
            << ", Memory: " << messagePool_.getMemoryUsage() / 1024 << " KB";
    }
    
    return oss.str();
}

void SocketServer::enableUltraCompactMessages(bool enable) {
    useUltraCompactFormat_ = enable;
    if (enable) {
        useCompactFormat_ = false; // Disable compact format when ultra-compact is enabled
    }
    std::cout << "Ultra-compact messages " << (enable ? "enabled" : "disabled") << std::endl;
    std::cout << "Message size: " << getMessageSize() << " bytes" << std::endl;
}

void SocketServer::enableZeroCopyBuffers(bool enable) {
    zeroCopyBuffersEnabled_ = enable;
    std::cout << "Zero-copy buffers " << (enable ? "enabled" : "disabled") << std::endl;
}

std::string SocketServer::getZeroCopyBufferStats() const {
    std::ostringstream oss;
    oss << "Zero-Copy Buffer - "
        << "Available: " << zeroCopyBuffer_.getAvailableBuffers()
        << ", Total: " << zeroCopyBuffer_.getTotalBuffers()
        << ", Buffer Size: " << zeroCopyBuffer_.getBufferSize() << " bytes";
    return oss.str();
}

void SocketServer::serverLoop() {
    const int MAX_EVENTS = 1000;
    struct epoll_event events[MAX_EVENTS];
    
    // Create epoll instance
    int epollFd = epoll_create1(0);
    if (epollFd == -1) {
        std::cerr << "Failed to create epoll: " << strerror(errno) << std::endl;
        return;
    }
    
    // Add server socket to epoll
    struct epoll_event event;
    event.events = EPOLLIN;
    event.data.fd = serverSocket_;
    epoll_ctl(epollFd, EPOLL_CTL_ADD, serverSocket_, &event);
    
    while (running_) {
        int numEvents = epoll_wait(epollFd, events, MAX_EVENTS, 100);
        
        if (numEvents == -1) {
            if (errno == EINTR) continue;
            std::cerr << "epoll_wait failed: " << strerror(errno) << std::endl;
            break;
        }
        
        for (int i = 0; i < numEvents; ++i) {
            if (events[i].data.fd == serverSocket_) {
                // New connection
                struct sockaddr_in clientAddr;
                socklen_t clientAddrLen = sizeof(clientAddr);
                
                int clientSocket = accept(serverSocket_, (struct sockaddr*)&clientAddr, &clientAddrLen);
                if (clientSocket == -1) {
                    continue;
                }
                
                // Set client socket options for high performance
                int opt = 1;
                setsockopt(clientSocket, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
                
                // Set non-blocking mode
                int flags = fcntl(clientSocket, F_GETFL, 0);
                fcntl(clientSocket, F_SETFL, flags | O_NONBLOCK);
                
                // Add to epoll
                struct epoll_event clientEvent;
                clientEvent.events = EPOLLIN | EPOLLET;
                clientEvent.data.fd = clientSocket;
                epoll_ctl(epollFd, EPOLL_CTL_ADD, clientSocket, &clientEvent);
                
                // Add to client list - Lock-free
                if (connectionCount_.load() < static_cast<int>(maxConnections_)) {
                    clientSockets_.push_back(clientSocket);
                    connectionCount_.fetch_add(1, std::memory_order_relaxed);
                } else {
                    close(clientSocket);
                }
                
                std::cout << "New client connected: " << inet_ntoa(clientAddr.sin_addr) 
                          << ":" << ntohs(clientAddr.sin_port) << std::endl;
            } else {
                // Client data
                handleClient(events[i].data.fd);
            }
        }
    }
    
    close(epollFd);
}

void SocketServer::handleClient(int clientSocket) {
    if (useUltraCompactFormat_) {
        // Handle ultra-compact message format for maximum performance
        UltraCompactMessage msg;
        if (receiveUltraCompactMessage(clientSocket, msg)) {
            uint64_t currentTime = HighPrecisionTimer::now();
            uint64_t latency = currentTime - msg.timestamp;
            
            lockFreeStats_.updateLatency(latency);
            
            msg.timestamp = currentTime;
            msg.updateChecksum(); // Update checksum after timestamp change
            sendUltraCompactMessage(clientSocket, msg);
        }
    } else if (useCompactFormat_) {
        // Handle compact message format
        CompactMessage msg;
        if (receiveCompactMessage(clientSocket, msg)) {
            uint64_t currentTime = HighPrecisionTimer::now();
            uint64_t latency = currentTime - msg.timestamp;
            
            lockFreeStats_.updateLatency(latency);
            
            msg.timestamp = currentTime;
            sendCompactMessage(clientSocket, msg);
        }
    } else {
        // Handle standard message format
        Message msg;
        if (receiveMessage(clientSocket, msg)) {
            uint64_t currentTime = HighPrecisionTimer::now();
            uint64_t latency = currentTime - msg.timestamp;
            
            lockFreeStats_.updateLatency(latency);
            
            msg.timestamp = currentTime;
            sendMessage(clientSocket, msg);
        }
    }
}

bool SocketServer::sendMessage(int clientSocket, const Message& msg) {
    ssize_t bytesSent = send(clientSocket, &msg, sizeof(msg), MSG_NOSIGNAL);
    return bytesSent == sizeof(msg);
}

bool SocketServer::sendCompactMessage(int clientSocket, const CompactMessage& msg) {
    ssize_t bytesSent = send(clientSocket, &msg, sizeof(msg), MSG_NOSIGNAL);
    return bytesSent == sizeof(msg);
}

bool SocketServer::receiveMessage(int clientSocket, Message& msg) {
    ssize_t bytesReceived = recv(clientSocket, &msg, sizeof(msg), MSG_NOSIGNAL);
    if (bytesReceived == 0) {
        // Client disconnected - Lock-free
        auto it = std::find(clientSockets_.begin(), clientSockets_.end(), clientSocket);
        if (it != clientSockets_.end()) {
            clientSockets_.erase(it);
            connectionCount_.fetch_sub(1, std::memory_order_relaxed);
        }
        close(clientSocket);
        return false;
    }
    return bytesReceived == sizeof(msg);
}

bool SocketServer::receiveCompactMessage(int clientSocket, CompactMessage& msg) {
    ssize_t bytesReceived = recv(clientSocket, &msg, sizeof(msg), MSG_NOSIGNAL);
    if (bytesReceived == 0) {
        // Client disconnected - Lock-free
        auto it = std::find(clientSockets_.begin(), clientSockets_.end(), clientSocket);
        if (it != clientSockets_.end()) {
            clientSockets_.erase(it);
            connectionCount_.fetch_sub(1, std::memory_order_relaxed);
        }
        close(clientSocket);
        return false;
    }
    return bytesReceived == sizeof(msg);
}

bool SocketServer::sendUltraCompactMessage(int clientSocket, const UltraCompactMessage& msg) {
    ssize_t bytesSent = send(clientSocket, &msg, sizeof(msg), MSG_NOSIGNAL);
    return bytesSent == sizeof(msg);
}

bool SocketServer::receiveUltraCompactMessage(int clientSocket, UltraCompactMessage& msg) {
    ssize_t bytesReceived = recv(clientSocket, &msg, sizeof(msg), MSG_NOSIGNAL);
    if (bytesReceived == 0) {
        // Client disconnected - Lock-free
        auto it = std::find(clientSockets_.begin(), clientSockets_.end(), clientSocket);
        if (it != clientSockets_.end()) {
            clientSockets_.erase(it);
            connectionCount_.fetch_sub(1, std::memory_order_relaxed);
        }
        close(clientSocket);
        return false;
    }
    return bytesReceived == sizeof(msg);
}

void SocketServer::updateLatencyStats(uint64_t latency) {
    // This method is now deprecated - use lockFreeStats_.updateLatency() instead
    lockFreeStats_.updateLatency(latency);
}

} // namespace hft 