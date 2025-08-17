#include "SocketServer.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <signal.h>

namespace hft {

std::atomic<bool> g_running(true);

void signalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
        g_running = false;
    }
}

} // namespace hft

int main() {
    std::cout << "HFT Socket Server - Service + Singleton Architecture" << std::endl;
    std::cout << "Target Latency: < 10 microseconds" << std::endl;
    std::cout << "==================================================" << std::endl;
    
    // Set up signal handling
    signal(SIGINT, hft::signalHandler);
    signal(SIGTERM, hft::signalHandler);
    
    try {
        // Get singleton instance
        auto& server = hft::SocketServer::getInstance();
        
        // Configure server
        server.setPort(8080);
        server.setMaxConnections(1000);
        
        // Enable optimizations
        server.enableCpuAffinity(true);
        server.enableUltraCompactMessages(true); // Use ultra-compact messages for maximum performance
        server.enableMemoryPooling(true); // Enable memory pooling for better performance
        server.enableSimdProcessing(true); // Enable SIMD processing for vectorized operations
        server.enableZeroCopyBuffers(true); // Enable zero-copy buffers for ultra-low latency
        
        // Initialize and start server
        if (!server.initialize()) {
            std::cerr << "Failed to initialize server" << std::endl;
            return 1;
        }
        
        if (!server.start()) {
            std::cerr << "Failed to start server" << std::endl;
            return 1;
        }
        
        std::cout << "Server started successfully" << std::endl;
        std::cout << "Press Ctrl+C to stop the server" << std::endl;
        
        // Keep server running
        while (hft::g_running) {
            std::this_thread::sleep_for(std::chrono::seconds(5));
            
            // Print status every 5 seconds
            std::cout << server.getStatus() << std::endl;
            std::cout << server.getLatencyStats() << std::endl;
            std::cout << server.getMemoryPoolStats() << std::endl;
            std::cout << server.getZeroCopyBufferStats() << std::endl;
            std::cout << "---" << std::endl;
        }
        
        // Stop server
        server.stop();
        std::cout << "Server stopped" << std::endl;
        
    } catch (...) {
        std::cerr << "Exception occurred" << std::endl;
        return 1;
    }
    
    return 0;
} 